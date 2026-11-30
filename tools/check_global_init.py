#!/usr/bin/env python3
"""检查全局变量是否都在定义处带初值。

Detect file-scope variable definitions that lack an initialiser. Unlike local
declarations, globals may be *forward-declared* (`static const T g_x;`) before
their definition (`static const T g_x = {...};`) — those must NOT be touched,
otherwise the initialiser would turn the declaration into a second definition.

用法 / Usage:
    python tools/check_global_init.py          # 列出缺初值的全局定义
    python tools/check_global_init.py --root src

判定 / Approach:
  1. 只考察花括号栈为空（文件作用域）的语句。
  2. 语句必须是「类型 + 声明符列表」形态（复用 parse_declaration）。
  3. 对同名变量：若文件中存在**另一处带初值的定义**，则本次是前置声明，跳过。
  4. 剩下的、且声明符缺初值的即为问题。
"""

import argparse
import collections
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import check_init as ci  # noqa: E402

IDENT = re.compile(r'[A-Za-z_]\w*')


def decl_names(type_prefix, decls):
    """从声明符列表提取 (变量名, 是否带初值)。数组下标里的标识符不算名字。"""
    out = []
    for i, d in enumerate(decls):
        head = ci.strip_top_initializer(d)
        head = re.sub(r'\[[^\]]*\]', ' ', head)      # 去掉数组维度
        words = IDENT.findall(head)
        if not words:
            continue
        name = words[-1] if i == 0 else words[0]
        out.append((name, ci.has_top_initializer(d)))
    return out


def scan(path):
    """返回 [(行号, 语句, [缺初值的变量名])]。"""
    text = ci.strip_comments_for_init(
        open(path, encoding="utf-8", errors="replace").read())
    lines = text.split("\n")
    stacks = ci.brace_contexts(text)
    entries = []           # (行号, stmt, parsed)
    init_names = set()     # 带初值的全局变量名
    for start, stmt, ctx in ci.split_statements(lines, stacks):
        if ctx:
            continue
        parsed = ci.parse_declaration(stmt)
        if parsed is None:
            continue
        tp, decls = parsed
        for name, has_init in decl_names(tp, decls):
            if has_init:
                init_names.add(name)
        entries.append((start + 1, stmt, parsed))

    findings = []
    for ln, stmt, (tp, decls) in entries:
        missing = [n for n, h in decl_names(tp, decls)
                   if not h and n not in init_names]
        if missing:
            findings.append((ln, stmt.strip(), missing))
    return findings


def main():
    ap = argparse.ArgumentParser(description="检查全局变量是否已初始化")
    ap.add_argument("--root", default=os.path.join(ROOT, "src"))
    args = ap.parse_args()

    total = 0
    for dirpath, _, names in os.walk(args.root):
        for nm in sorted(names):
            if not nm.endswith((".c", ".h")):
                continue
            path = os.path.join(dirpath, nm)
            found = scan(path)
            if not found:
                continue
            rel = os.path.relpath(path, ROOT)
            for ln, stmt, missing in found:
                print("%s:%d  [%s]  %s" % (rel, ln, ",".join(missing), stmt))
            total += len(found)
    print()
    print("uninitialized globals: %d" % total)
    print("RESULT: %s" % ("OK" if total == 0 else "FAIL"))
    sys.exit(0 if total == 0 else 1)


if __name__ == "__main__":
    main()
