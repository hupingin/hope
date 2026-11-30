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
from check_init import (scan, parse_declaration, has_top_initializer,  # noqa: E402
                        BUILTIN, is_type_token)
from check_global_init import scan as global_scan  # noqa: E402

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


LINE_DECL = re.compile(
    r'^(?P<indent>\s*)(?P<body>.+?)(?P<tail>;[ \t]*(?:/\*.*)?)$')


def fix_text(body):
    """对一条声明体（不含 `;`）补齐缺初值的声明符，返回新文本；无变化返回 None。

    Fill in initialisers for every declarator lacking one. Works on the
    declarator level so partially-initialised lists are handled:
    `int y, ymin = 0x7fffffff` -> `int y = 0, ymin = 0x7fffffff`.
    """
    parsed = parse_declaration(body)
    if parsed is None:
        return None
    type_prefix, decls = parsed
    type_tokens = type_prefix.split()
    out = []
    changed = False
    for d in decls:
        if has_top_initializer(d):
            out.append(d)
        else:
            out.append("%s = %s" % (d, init_for(type_tokens, d)))
            changed = True
    if not changed:
        return None
    return "%s %s" % (type_prefix, ", ".join(out))


def fix_line(line):
    """尝试修复一行声明，返回新行；无法处理返回 None。"""
    m = LINE_DECL.match(line.rstrip("\n"))
    if not m:
        return None
    new_body = fix_text(m.group("body").strip())
    if new_body is None:
        return None
    return "%s%s%s" % (m.group("indent"), new_body, m.group("tail"))


def process(path, dry):
    raw = open(path, encoding="utf-8").read()
    lines = raw.split("\n")
    flagged = {ln for ln, _ in scan(path)}
    flagged |= {ln for ln, _, _ in global_scan(path)}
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
