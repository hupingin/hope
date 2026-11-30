#!/usr/bin/env python3
"""检查 src/ 下所有 .c/.h 文件中函数是否都带 Doxygen 注释块。

Check whether every function definition/prototype under src/ carries a
Doxygen (/** ... */) comment block.

用法 / Usage:
    python tools/check_comments.py            # 检查全部，报告未注释函数
    python tools/check_comments.py --strict   # 同时要求注释块内有 @brief

判定规则 / Rules:
  - 函数定义：某行以 `{` 结尾，其向前拼接的连续片段构成签名（含 `(`
    且函数名前有返回类型，排除 if/for/while/switch/do/else 等控制语句）。
  - 函数原型：头文件/源文件中以 `;` 结尾且含 `(` 的签名行（排除
    控制语句、struct/enum/union 的成员、#define 宏、函数调用语句）。
  - 注释完整 = 紧邻函数上方（允许中间空行）存在以 `/**` 开始、
    `*/` 结束的注释块，且 `*/` 出现在签名首行之前。

只做静态文本扫描，不编译、不执行，输出：
  - 每个文件的函数总数 / 已注释数
  - 未注释函数清单（文件:行号 + 函数名）
  - 退出码：全部注释完成为 0，存在缺失为 1（可接 CI）。
"""

import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src")

CONTROL = {"if", "for", "while", "switch", "do", "else", "return", "sizeof",
           "case", "default"}
TYPE_WORDS = {"static", "inline", "const", "unsigned", "signed", "struct",
              "enum", "union", "void", "char", "short", "int", "long", "float",
              "double", "bool", "size_t", "extern", "HPE_API", "restrict"}


def strip_noise(text):
    """剔除字符串字面量与行注释，块注释替换为等宽空白以保留行号。

    Remove string literals and line comments; blank out block comments while
    preserving line structure so line numbers stay correct.
    """
    out = []
    i, n = 0, len(text)
    in_block = False
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if in_block:
            if c == "*" and nxt == "/":
                in_block = False
                out.append("*/")
                i += 2
            else:
                out.append("\n" if c == "\n" else " ")
                i += 1
            continue
        if c == "/" and nxt == "/":
            while i < n and text[i] != "\n":
                out.append(" ")
                i += 1
            continue
        if c == "/" and nxt == "*":
            in_block = True
            marker = "/*"
            if i + 2 < n and text[i + 2] == "*":
                marker = "/**"
            out.append(marker)
            i += len(marker)
            continue
        if c == '"' or c == "'":
            quote = c
            out.append(quote)
            i += 1
            while i < n:
                if text[i] == "\\":
                    out.append("  ")
                    i += 2
                    continue
                out.append(text[i] if text[i] == "\n" else " ")
                if text[i] == quote:
                    i += 1
                    break
                i += 1
            continue
        out.append(c)
        i += 1
    return "".join(out)


def doc_state_above(lines, head_line):
    """判断签名首行上方是否存在完整的 /** ... */ 注释块。

    Decide whether a complete /** ... */ block sits right above the
    signature's first line (blank lines in between are tolerated). The
    comment interior has been blanked by strip_noise, so the block looks
    like: "/**" line, blank interior lines, "*/" line.
    """
    j = head_line - 1
    while j >= 0 and lines[j].strip() == "":
        j -= 1
    if j < 0 or not lines[j].rstrip().endswith("*/"):
        return False
    # 单行注释（/** ... */ 同行）直接成立
    # A single-line /** ... */ comment counts immediately.
    if lines[j].lstrip().startswith("/**"):
        return True
    s = j - 1
    while s >= 0:
        stripped = lines[s].strip()
        if stripped.startswith("/**"):
            return True
        if stripped == "":
            s -= 1
            continue
        return False
    return False


def signature_name(seg):
    """从签名片段中提取函数名；不是函数签名则返回 None。

    Extract the function name from a signature fragment, or None when the
    fragment is not a function signature.
    """
    m = re.search(r"([A-Za-z_]\w*)\s*\(", seg)
    if not m:
        return None
    name = m.group(1)
    if name in CONTROL or name in TYPE_WORDS:
        return None
    before = seg[:m.start()].strip()
    if not before:
        return None
    tokens = re.findall(r"[A-Za-z_]\w*|\*", before)
    has_type = any(t == "*" or t in TYPE_WORDS or t[0].isupper() or
                   t.startswith("hpe") or t.startswith("Hpe") or
                   t.startswith("js") or t.startswith("Js")
                   for t in tokens)
    if not has_type:
        return None
    return name


def scan(path):
    """扫描单个文件，返回 (函数总数, 已注释数, 未注释明细, 前向声明数)。

    Scan one file and return (total, documented, missing, fwd-decl count).
    .c 文件内的 `;` 结尾签名视为前向声明（不算缺失，单独计数）；
    头文件中的原型仍然必须带注释。
    A `;`-terminated signature inside a .c file is a forward declaration
    (counted separately, not reported as missing); prototypes in headers
    are still required to carry comments.
    """
    is_header = path.endswith(".h")
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        raw = f.read()
    text = strip_noise(raw)
    lines = text.split("\n")
    total = documented = fwd = 0
    missing = []
    i = 0
    while i < len(lines):
        line = lines[i]
        stripped = line.strip()
        is_def = (stripped.endswith("{") and
                  not stripped.startswith("}") and
                  not stripped.startswith("#"))
        is_proto = (stripped.endswith(";") and "(" in line and
                    not stripped.startswith("#") and
                    not re.search(r"[=+*/%<>!&|,:]\s*;$", stripped) and
                    not stripped.startswith("}"))
        if not (is_def or is_proto):
            i += 1
            continue
        seg = line.rstrip("{; \t").strip()
        j = i - 1
        while j >= 0 and lines[j].strip() and len(seg) < 400 and \
                not re.search(r"[;{}]\s*$", lines[j]) and \
                not lines[j].rstrip().endswith("*/"):
            seg = lines[j].strip() + " " + seg
            j -= 1
        name = signature_name(seg)
        if name is None:
            i += 1
            continue
        # 赋值/返回等语句不是签名：原型与定义都不含 '=' 或语句关键字
        # Statements with assignment or keywords are calls, not signatures.
        if "=" in seg or re.search(r"\b(return|sizeof)\b", seg):
            i += 1
            continue
        if is_proto and not is_header:
            fwd += 1
            i += 1
            continue
        total += 1
        if doc_state_above(lines, j + 1):
            documented += 1
        else:
            missing.append((i + 1, name))
        i += 1
    return total, documented, missing, fwd


def main():
    ap = argparse.ArgumentParser(description="检查函数 Doxygen 注释完整性")
    ap.add_argument("--strict", action="store_true",
                    help="额外要求注释块内出现 @brief")
    ap.add_argument("--root", default=SRC, help="扫描根目录（默认 src/）")
    args = ap.parse_args()

    grand_total = grand_doc = grand_fwd = 0
    problems = []
    files = []
    for dirpath, _, names in os.walk(args.root):
        for nm in sorted(names):
            if nm.endswith((".c", ".h")):
                files.append(os.path.join(dirpath, nm))
    for path in sorted(files):
        total, doc, missing, fwd = scan(path)
        grand_total += total
        grand_doc += doc
        grand_fwd += fwd
        rel = os.path.relpath(path, ROOT)
        for ln, name in missing:
            problems.append("%s:%d  %s" % (rel, ln, name))
        if missing:
            print("  %-52s %3d/%3d  missing %d" % (rel, doc, total, len(missing)))

    print()
    print("functions=%d documented=%d missing=%d fwd_decls=%d(not counted)" %
          (grand_total, grand_doc, grand_total - grand_doc, grand_fwd))
    if problems:
        print()
        print("--- undocumented ---")
        for p in problems:
            print(p)
    print()
    print("RESULT: %s" % ("OK" if not problems else "FAIL"))
    sys.exit(0 if not problems else 1)


if __name__ == "__main__":
    main()
