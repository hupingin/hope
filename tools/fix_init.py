#!/usr/bin/env python3
"""为未初始化的局部变量声明补上初值。

Insert initialisers for local declarations that lack one, per the project rule
"every variable must be initialised at its declaration".

用法 / Usage:
    python tools/fix_init.py --dry     # 只打印将要做的修改
    python tools/fix_init.py           # 实际写入

初值规则 / Initialiser rules:
  指针（含 `*`）        -> `= NULL`
  数组（含 `[`）        -> `= {0}`
  内建数值类型          -> `= 0`
  其余（结构体/联合/枚举）-> `= {0}`
多声明符逐个补：`int a, b;` -> `int a = 0, b = 0;`

仅处理**单行**声明；跨行声明会被报告出来，交由人工处理。
"""

import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from check_init import scan, BUILTIN, QUALIFIERS, is_type_token  # noqa: E402

NUMERIC = BUILTIN - {"void", "FILE"}


def type_prefix(tokens):
    """返回类型说明符 token 个数。"""
    idx = 0
    prev = None
    while idx < len(tokens) and is_type_token(tokens[idx], prev):
        prev = tokens[idx]
        idx += 1
    return idx


def init_for(type_tokens, decl):
    """按类型与声明符给出初值字面量。数组优先于指针（指针数组也要 `{0}`）。"""
    if "[" in decl:
        return "{0}"
    if "*" in decl:
        return "NULL"
    if any(t in NUMERIC for t in type_tokens):
        return "0"
    return "{0}"


def split_declarators(rest):
    """把「剩余声明符串」按顶层逗号拆分（保持各自原文片段）。"""
    parts = []
    depth = 0
    cur = ""
    for ch in rest:
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(cur)
            cur = ""
        else:
            cur += ch
    if cur.strip():
        parts.append(cur)
    return parts


DECL_LINE = re.compile(
    r'^(?P<indent>\s*)(?P<type>(?:\w+\s+)+)(?P<rest>\*?\s*\w+.*?)(?P<tail>;\s*(?:/\*.*)?)$')


def fix_line(line):
    """尝试修复一行声明，返回新行；无法处理返回 None。"""
    m = DECL_LINE.match(line.rstrip("\n"))
    if not m:
        return None
    indent = m.group("indent")
    type_str = m.group("type").rstrip()
    type_tokens = type_str.split()
    rest = m.group("rest")
    tail = m.group("tail")
    if "=" in rest:
        return None
    decls = split_declarators(rest)
    if not decls:
        return None
    out = []
    for d in decls:
        stripped = d.strip()
        if not stripped:
            continue
        init = init_for(type_tokens, stripped)
        out.append("%s = %s" % (stripped, init))
    if not out:
        return None
    return "%s%s %s%s" % (indent, type_str, ", ".join(out), tail)


def process(path, dry):
    raw = open(path, encoding="utf-8").read()
    lines = raw.split("\n")
    flagged = {ln for ln, _ in scan(path)}
    if not flagged:
        return 0, []
    changed = 0
    skipped = []
    for ln in sorted(flagged):
        i = ln - 1
        if i >= len(lines):
            continue
        orig = lines[i]
        if ";" not in orig:
            skipped.append((ln, orig.strip()))
            continue
        new = fix_line(orig)
        if new is None or new == orig:
            skipped.append((ln, orig.strip()))
            continue
        lines[i] = new
        changed += 1
    if not dry and changed:
        open(path, "w", encoding="utf-8", newline="\n").write("\n".join(lines))
    return changed, skipped


def main():
    ap = argparse.ArgumentParser(description="批量补全变量初始化")
    ap.add_argument("--root", default=os.path.join(ROOT, "src"))
    ap.add_argument("--dry", action="store_true")
    args = ap.parse_args()

    total = 0
    allskipped = []
    for dirpath, _, names in os.walk(args.root):
        for nm in sorted(names):
            if not nm.endswith((".c", ".h")):
                continue
            path = os.path.join(dirpath, nm)
            n, sk = process(path, args.dry)
            if n:
                rel = os.path.relpath(path, ROOT)
                print("%4d  %s" % (n, rel))
            total += n
            for ln, stmt in sk:
                allskipped.append("%s:%d  %s" % (
                    os.path.relpath(path, ROOT), ln, stmt))
    print()
    print("fixed=%d%s" % (total, " (dry)" if args.dry else ""))
    if allskipped:
        print("--- skipped (需人工) ---")
        for s in allskipped:
            print(s)
    sys.exit(0)


if __name__ == "__main__":
    main()
