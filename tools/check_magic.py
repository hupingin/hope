#!/usr/bin/env python3
"""语义魔法值自查器 / Semantic magic-number audit.

扫描 `src/**/*.c` 与 `src/**/*.h`，列出「未命名的语义魔法值」候选：
数值字面量中既非结构性数字（0/1/位模式/下标/循环控制/移位位数/小整数维度），
又未被 `#define` 命名成常量者。

Usage / 用法:
    python tools/check_magic.py              # 分组报告（人能读的候选清单）
    python tools/check_magic.py --by-value   # 按「数值」归并（同值不同后缀合并）
    python tools/check_magic.py --top 40     # 只看最高频的 40 组
    python tools/check_magic.py --baseline   # 写/刷新 tools/magic_baseline.json
    python tools/check_magic.py --check      # 与基线比对，新增候选则退出码 1
    python tools/check_magic.py --json       # 机器可读输出
    python tools/check_magic.py --explain 0xFFu   # 打印某个 token 的判定理由

判定规则与白名单见 AGENTS.md「语义魔法值必须命名常量（硬约束）」。
"""

import argparse
import bisect
import collections
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'src')
BASELINE = os.path.join(ROOT, 'tools', 'magic_baseline.json')

NUM_RE = re.compile(
    r'(?<![\w.])'
    r'(?:0[xX][0-9a-fA-F]+[uUlL]*|0[bB][01]+[uUlL]*|(?:\d+\.\d*|\.\d+|\d+)(?:[eE][+-]?\d+)?[fFlLuU]*)'
)

STRUCT_INT_MAX = 16                       # <= 此值的整数视为维度/计数/分量
BIT_WIDTH_INTS = {32, 64}                 # 显式位宽（int32/64、掩码宽度）
PLAIN_COEFFS = {                          # 显而易见的算术系数（比例/百分比）
    '0.5f', '0.5', '0.25f', '0.25', '2.0f', '2.0', '4.0f', '4.0',
    '0.1f', '0.1', '0.01f', '0.01', '10.0f', '10.0', '100.0f', '100.0',
    '1.5f', '1.5', '3.0f', '0.75f', '0.8f', '0.2f', '0.4f', '0.6f',
}
SUFFIXES = 'uUlLfF'


def strip_code(code):
    """把注释与字符串/字符字面量替换成空格（保留换行与偏移）。"""
    out = list(code)
    n = len(code)
    i = 0
    while i < n:
        c = code[i]
        if c == '/' and i + 1 < n and code[i + 1] == '/':
            j = i
            while j < n and code[j] != '\n':
                out[j] = ' '
                j += 1
            i = j
        elif c == '/' and i + 1 < n and code[i + 1] == '*':
            j = i
            while j < n and not (code[j] == '*' and j + 1 < n and code[j + 1] == '/'):
                if code[j] != '\n':
                    out[j] = ' '
                j += 1
            for k in (j, j + 1):
                if k < n and code[k] != '\n':
                    out[k] = ' '
            i = j + 2
        elif c in '"\'':
            quote = c
            j = i + 1
            out[i] = ' '
            while j < n:
                if code[j] == '\\':
                    if j < n:
                        out[j] = ' '
                    if j + 1 < n and code[j + 1] != '\n':
                        out[j + 1] = ' '
                    j += 2
                    continue
                if code[j] == quote:
                    out[j] = ' '
                    j += 1
                    break
                if code[j] == '\n':
                    break
                out[j] = ' '
                j += 1
            i = j
        else:
            i += 1
    return ''.join(out)


def strip_suffix(tok):
    """剥掉 C 字面量的类型后缀。

    十六进制里 `f`/`F` 是**数字**（0xEF 是 239 而非 0xE），只能剥 u/U/l/L；
    `0b` 前缀只含 0/1，`rstrip` 安全。
    """
    if tok[:2].lower() == '0x':
        return tok.rstrip('uUlL')
    return tok.rstrip(SUFFIXES)


def numeric_value(tok):
    """解析字面量 token -> (is_int, value)；失败返回 (False, None)。"""
    raw = strip_suffix(tok)
    if not raw:
        return (False, None)
    try:
        if raw[:2].lower() == '0x':
            return (True, int(raw, 16))
        if raw[:2].lower() == '0b':
            return (True, int(raw[2:], 2))
        if re.fullmatch(r'\d+', raw):
            return (True, int(raw))
        return (False, float(raw))
    except ValueError:
        return (False, None)


def is_bit_pattern(text):
    """十六进制/二进制字面量表达「位模式」时放行。

    判据：置位为一段**连续 1**，且这段 1 贴着字节的某条边界——
      * 低位边界（bit 0）：0x0F/0x3F/0xFF/0xFFFF…（取低 n 位）
      * 高位边界（bit 7）：0x80/0xC0/0xE0/0xF0/0xF8/0xFC/0xFE/0xFF…（UTF-8 引导字节前缀）
      * 整字节段：0xFF00/0xFF00FF00/0xFFFFFFFF…
    这些是掩码/前缀模式，属结构性位模式，不算语义魔值。
    """
    raw = strip_suffix(text)
    low = raw.lower()
    if low[:2] == '0x':
        try:
            v = int(raw, 16)
        except ValueError:
            return False
    elif low[:2] == '0b':
        try:
            v = int(raw[2:], 2)
        except ValueError:
            return False
    else:
        return False
    if v <= 0 or v.bit_length() > 64:
        return False
    ones = bin(v).count('1')
    lowest = (v & -v).bit_length() - 1
    highest = v.bit_length() - 1
    if (v >> lowest) != ((1 << ones) - 1):
        return False                      # 置位必须连续
    if lowest == 0:
        return True                       # 低位边界掩码
    if highest % 8 == 7:
        return True                       # 高位边界前缀（贴 bit 7/15/…）
    return lowest % 8 == 0 and ones % 8 == 0   # 整字节段


def classify_position(line, col, tok):
    """按字面量在行内的位置判定它是否属结构性用途。"""
    pre = line[:col]
    post = line[col + len(tok):]
    if re.search(r'\b(for|while)\s*\([^;)]*$', pre):
        return 'loop-control'
    if re.search(r'\[\s*[^\[\]]*$', pre):
        return 'index'
    if re.search(r'(?<![=!<>+\-*/%&|^])(<<|>>)\s*$', pre) or re.match(r'^\s*(<<|>>)', post):
        return 'shift'
    if re.search(r'\b(hpe_rgb|hpe_rgba|hpe_hsl)\s*\([^()]*$', pre):
        return 'colour-data'
    return 'value'


INIT_OPEN_RE = re.compile(r'=\s*\{')


def is_table_row(line, in_init=False):
    """判断该行是否为常量表数据行（色表 / Unicode 范围表 / 码表 / 映射表…）。

    四类形态都算：
      1) 单行聚合初始化 `{a, b, c},`；
      2) 多行初始化列表里的一行——`0x20AC, 0x0081, 0x201A, …` 这种
         「整行只由数字、逗号、空白、花括号与注释残片组成」的行；
      3) switch 分派标签行 `case 0x231A: /* watch */`——码点是分派**数据**，
         枚举本身即为该分支的全部含义，命名常量只会多一层间接；
      4) 声明初始化列表的内部行（`in_init=True`）——形如
         `static const uint16_t k_len_base[29] = {` 之后到配对 `}` 之间的所有行，
         里面的数值是 DEFLATE/JPEG 等规范规定的**表数据**，不是可复用的领域常量。
    这类数字是**数据**而非可复用的领域常量，按宪法豁免。
    """
    s = line.strip()
    if not s:
        return True
    if in_init:
        return True
    if s.startswith('{') and s.count(',') >= 2 and (s.endswith('},') or s.endswith('}') or s.endswith('};')):
        return True
    if re.match(r'case\b', s):
        return True
    # 多行列表行：整行只由数值、逗号、花括号、分号与空白组成，且逗号 >= 3
    #（数据表特征，避免把跨行函数实参列表误判为数据）。
    residue = NUM_RE.sub('', s)
    for ch in '{};,()':
        residue = residue.replace(ch, '')
    residue = residue.strip()
    if not residue and s.count(',') >= 3:
        return True
    return False


def scan_init_regions(clean_lines):
    """标出「初始化列表」覆盖的行号（1 起，含首尾）。

    触发形态：行内含 `= {`，且从该花括号起在本行**未被配平**（即初始化列表跨行）。
    一旦开启就以花括号配平结束，避免把 `if (x) {`、结构体与函数体误当数据表。
    """
    inside = set()
    depth = 0
    for idx, line in enumerate(clean_lines, 1):
        if depth > 0:
            inside.add(idx)
            depth += line.count('{') - line.count('}')
            if depth < 0:
                depth = 0
            continue
        m = INIT_OPEN_RE.search(line)
        if not m:
            continue
        opens = line[m.start():].count('{') - line[m.start():].count('}')
        if opens > 0:
            inside.add(idx)
            depth = opens
    return inside


def is_named_slot(line):
    """判断该行是否本身就是「命名槽位」——枚举成员 / 常量表项。

    形如 `FN_BOUND = 32,`、`k_ta_count = 12,`、`_foo = 7`：数字左侧的标识符
    就是它的名字，无需再加一层宏。用全大写（本项目常量约定）或 `k_` 前缀识别，
    并要求右侧除数字外只剩逗号/分号，避免把局部变量初始化 `int cap = 64;` 放进来。
    """
    m = re.match(r'\s*([A-Za-z_]\w*)\s*=\s*[^,;]+[,;]?\s*$', line)
    if not m:
        return False
    name = m.group(1)
    return name.isupper() or name.startswith('k_')


def judge(line, col, tok, in_init=False):
    """返回 (allow, reason)。allow=True 表示不算语义魔法值。"""
    if re.match(r'\s*#\s*define\b', line):
        return (True, 'define')
    is_int, value = numeric_value(tok)
    if value is None:
        return (True, 'unparsable')
    if value in (0, 1):
        return (True, 'zero-or-one')
    if is_bit_pattern(tok):
        return (True, 'bit-pattern')
    if is_table_row(line, in_init):
        return (True, 'table-data')
    if is_named_slot(line):
        return (True, 'enum-member')
    pos = classify_position(line, col, tok)
    if pos == 'index':
        return (True, 'index')
    if pos == 'loop-control':
        return (True, 'loop-control')
    if pos == 'colour-data':
        return (True, 'colour-data')
    if pos == 'shift' and is_int and 0 <= value <= 63:
        return (True, 'shift-count')
    if is_int and 2 <= value <= STRUCT_INT_MAX:
        return (True, 'small-int')
    if tok in PLAIN_COEFFS:
        return (True, 'plain-coeff')
    if re.match(r'\s*#\s*(if|elif)\b', line):
        return (True, 'preproc-cond')
    return (False, 'candidate')


def iter_hits():
    files = []
    for root, _dirs, names in os.walk(SRC):
        for name in sorted(names):
            if name.endswith(('.c', '.h')):
                files.append(os.path.join(root, name).replace('\\', '/'))
    files.sort()
    for path in files:
        rel = os.path.relpath(path, ROOT).replace('\\', '/')
        with open(path, encoding='utf-8', errors='replace') as fh:
            code = fh.read()
        clean = strip_code(code)
        raw_lines = code.split('\n')
        init_lines = scan_init_regions(clean.split('\n'))
        newlines = [i for i, ch in enumerate(code) if ch == '\n']
        for m in NUM_RE.finditer(clean):
            tok = m.group(0)
            idx = bisect.bisect_left(newlines, m.start())
            line = raw_lines[idx] if idx < len(raw_lines) else ''
            col = m.start() - (code.rfind('\n', 0, m.start()) + 1)
            allow, reason = judge(line, col, tok, (idx + 1) in init_lines)
            yield {
                'file': rel,
                'line': idx + 1,
                'col': col,
                'token': tok,
                'reason': reason,
                'allow': allow,
                'snippet': line.strip()[:100],
            }


def collect():
    cands = []
    allowed = collections.Counter()
    for hit in iter_hits():
        if hit['allow']:
            allowed[hit['reason']] += 1
        else:
            cands.append(hit)
    return cands, allowed


def key_of(hit, by_value):
    if not by_value:
        return hit['token']
    _is_int, value = numeric_value(hit['token'])
    return repr(value)


def group(cands, by_value=False):
    buckets = collections.OrderedDict()
    for hit in cands:
        buckets.setdefault(key_of(hit, by_value), []).append(hit)
    return sorted(buckets.items(), key=lambda kv: (-len(kv[1]), kv[0]))


def report(cands, allowed, by_value=False, limit=0):
    groups = group(cands, by_value)
    total = len(cands)
    print('语义魔法值候选：%d 处 / %d 组' % (total, len(groups)))
    print('放行（结构性数字）：%d 处' % sum(allowed.values()))
    for reason, count in sorted(allowed.items(), key=lambda kv: -kv[1]):
        print('    %-14s %6d' % (reason, count))
    print()
    if not groups:
        print('未发现语义魔法值候选 —— 通过。')
        return
    shown = groups[:limit] if limit else groups
    for key, hits in shown:
        files = collections.Counter(h['file'] for h in hits)
        where = ', '.join('%s×%d' % (f, n) for f, n in files.most_common(4))
        print('%6d  %-26s  %s' % (len(hits), key, where))
        for hit in hits[:3]:
            print('          %s:%d  %s' % (hit['file'], hit['line'], hit['snippet']))
        if len(hits) > 3:
            print('          … 其余 %d 处' % (len(hits) - 3))
    if limit and len(groups) > limit:
        print('\n（另有 %d 组未显示）' % (len(groups) - limit))


def load_baseline():
    if not os.path.exists(BASELINE):
        return None
    with open(BASELINE, encoding='utf-8') as fh:
        return json.load(fh)


def save_baseline(cands):
    budget = collections.defaultdict(collections.Counter)
    for hit in cands:
        budget[hit['file']][hit['token']] += 1
    data = {'files': {f: dict(c) for f, c in sorted(budget.items())}}
    with open(BASELINE, 'w', encoding='utf-8', newline='\n') as fh:
        json.dump(data, fh, indent=1, sort_keys=True)
        fh.write('\n')
    print('基线已写入 %s（%d 个文件 / %d 处候选）'
          % (os.path.relpath(BASELINE, ROOT), len(data['files']), len(cands)))


def check_against_baseline(cands):
    base = load_baseline()
    if base is None:
        print('缺少基线文件；先运行 python tools/check_magic.py --baseline', file=sys.stderr)
        return 1
    budget = collections.defaultdict(collections.Counter)
    for hit in cands:
        budget[hit['file']][hit['token']] += 1
    offenders = []
    for path, tokens in sorted(budget.items()):
        limit = base.get('files', {}).get(path, {})
        for token, count in sorted(tokens.items()):
            if count > limit.get(token, 0):
                offenders.append((path, token, count - limit.get(token, 0)))
    if not offenders:
        print('魔法值基线比对通过（无新增候选）。')
        return 0
    print('发现 %d 项超出基线的魔法值候选：' % len(offenders), file=sys.stderr)
    for path, token, extra in offenders:
        print('  %s  %s  +%d' % (path, token, extra), file=sys.stderr)
    return 1


def explain(token):
    is_int, value = numeric_value(token)
    print('token       : %s' % token)
    print('is_int      : %s' % is_int)
    print('value       : %r' % value)
    print('bit-pattern : %s' % is_bit_pattern(token))
    print('plain-coeff : %s' % (token in PLAIN_COEFFS))
    if value is None:
        print('判定        : unparsable（放行）')
    elif value in (0, 1):
        print('判定        : zero-or-one（放行）')
    elif is_bit_pattern(token):
        print('判定        : bit-pattern（放行）')
    elif is_int and 2 <= value <= STRUCT_INT_MAX:
        print('判定        : small-int（放行，维度/计数）')
    elif token in PLAIN_COEFFS:
        print('判定        : plain-coeff（放行，比例系数）')
    else:
        print('判定        : candidate（应当命名常量）')


def main():
    ap = argparse.ArgumentParser(description='语义魔法值自查 / semantic magic-number audit')
    ap.add_argument('--baseline', action='store_true', help='写/刷新 tools/magic_baseline.json')
    ap.add_argument('--check', action='store_true', help='与基线比对，超出则退出码 1')
    ap.add_argument('--json', action='store_true', help='机器可读输出')
    ap.add_argument('--explain', metavar='TOKEN', help='打印单个 token 的判定理由')
    ap.add_argument('--by-value', action='store_true', help='按数值归并（合并不同后缀）')
    ap.add_argument('--top', type=int, default=0, help='只显示最高频的 N 组（0=全部）')
    args = ap.parse_args()

    if args.explain:
        explain(args.explain)
        return 0

    cands, allowed = collect()
    if args.baseline:
        save_baseline(cands)
        return 0
    if args.check:
        return check_against_baseline(cands)
    if args.json:
        print(json.dumps({'candidates': cands, 'allowed': dict(allowed)},
                         ensure_ascii=False, indent=1))
        return 0
    report(cands, allowed, args.by_value, args.top)
    return 0


if __name__ == '__main__':
    sys.exit(main())
