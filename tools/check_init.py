#!/usr/bin/env python3
"""检查函数体内的局部变量是否都在声明处带初值。

Detect local variable declarations inside function bodies that lack an
initialiser, per the project rule "every variable must be initialised at its
declaration".

用法 / Usage:
    python tools/check_init.py            # 列出未初始化声明，退出码 0/1
    python tools/check_init.py --root src

判定思路 / Approach:
  1. 用 strip_noise 去掉字符串与注释（保留行号）。
  2. 维护花括号栈，判断当前是否位于**函数体**内：
     `{` 前最近的可见字符是 `)` → 函数体；是标识符/`struct X` → 结构体/联合/枚举体；
     是 `=` 等 → 初始化块。只有函数体内的语句才检查。
  3. 语句以 `;` 结束，且「语句头是类型说明符 + 声明符列表」、不含 `=` 与 `(`、不以
     控制关键字开头 → 视为未初始化的局部声明。

只做静态文本扫描；退出码 0 = 全部合规，1 = 存在缺失（可接 CI）。
"""

import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from check_comments import strip_noise  # noqa: E402

BUILTIN = {
    "void", "char", "short", "int", "long", "float", "double", "signed",
    "unsigned", "bool", "_Bool", "size_t", "ssize_t", "ptrdiff_t",
    "intptr_t", "uintptr_t", "wchar_t", "FILE",
    "int8_t", "int16_t", "int32_t", "int64_t",
    "uint8_t", "uint16_t", "uint32_t", "uint64_t",
}
QUALIFIERS = {"const", "static", "volatile", "register", "inline", "extern",
              "struct", "union", "enum"}
KEYWORDS_STMT = {"if", "else", "for", "while", "do", "switch", "case",
                 "default", "return", "goto", "break", "continue", "typedef"}

TYPE_TOKEN = re.compile(r'^[A-Za-z_]\w*$')


def is_type_token(tok, prev):
    """判断一个标识符是否可以充当类型说明符。"""
    if tok in QUALIFIERS:
        return True
    if tok in BUILTIN:
        return True
    if tok[0].isupper():
        return True
    if tok.endswith("_t"):
        return True
    # `struct Foo` / `enum Bar` 的第二个词
    if prev in ("struct", "union", "enum"):
        return True
    return False


def brace_contexts(text):
    """返回每一行「该行起点的花括号上下文栈」。栈元素 ∈ {func, tag, init, block}。

    Return, for each line, the brace-context stack at the line start. A brace
    following `)` opens a function body; following an identifier opens a
    struct/union/enum body; following `=` opens an initialiser; otherwise a
    plain block.
    """
    stacks = []
    stack = []
    i, n = 0, len(text)
    line = 0
    while i < n:
        c = text[i]
        if c == "\n":
            line += 1
            stacks.append(list(stack))
            i += 1
            continue
        if c == "{":
            j = i - 1
            while j >= 0 and text[j] in " \t\r\n":
                j -= 1
            prev = text[j] if j >= 0 else ""
            if prev == ")":
                stack.append("func")
            elif prev.isalnum() or prev == "_":
                # `struct Foo {` / `= {` 之外：标识符后跟 { 多为 tag 体
                stack.append("tag")
            elif prev == "=":
                stack.append("init")
            elif prev == ",":
                stack.append("init")
            else:
                stack.append("block")
            i += 1
            continue
        if c == "}":
            if stack:
                stack.pop()
            i += 1
            continue
        i += 1
    stacks.append(list(stack))
    while len(stacks) <= line:
        stacks.append(list(stack))
    return stacks


def split_statements(lines, stacks):
    """产出 (行号, 语句文本, 起始行栈)。按 `;` 与换行切分简单语句。"""
    out = []
    depth = 0
    buf = []
    buf_start = 0
    for i, ln in enumerate(lines):
        ctx = stacks[i] if i < len(stacks) else []
        s = ln.strip()
        if not buf:
            buf_start = i
        if s:
            buf.append(s)
        if ";" in ln:
            stmt = " ".join(buf)
            out.append((buf_start, stmt, ctx))
            buf = []
    return out


def declaration_kind(stmt):
    """若语句是「未初始化的局部声明」，返回 (类型头, 声明符列表)；否则 None。"""
    s = stmt.strip()
    if not s.endswith(";"):
        return None
    body = s[:-1].strip()
    if not body:
        return None
    if "=" in body:
        return None
    if "(" in body or ")" in body:
        return None
    if any(body.startswith(k + " ") or body == k for k in KEYWORDS_STMT):
        return None
    # 去掉尾随注释残留（strip_noise 已处理，稳妥起见）
    tokens = re.findall(r'[A-Za-z_]\w*|[*\[\]]|\d+', body)
    if not tokens:
        return None
    # 拆「类型说明符」前缀
    idx = 0
    prev = None
    while idx < len(tokens) and is_type_token(tokens[idx], prev):
        prev = tokens[idx]
        idx += 1
    if idx == 0:
        return None
    # 剩余部分必须是合法声明符列表：标识符 (* [n])? (, 同构)*
    rest = " ".join(tokens[idx:])
    if not rest:
        return None
    if not re.match(r'^(\*?\s*[A-Za-z_]\w*(\s*(\[[^\]]*\])*)\s*,?\s*)+$', rest):
        return None
    return body


def scan(path):
    """返回该文件未初始化声明列表 [(行号, 语句)]。"""
    text = strip_noise(open(path, encoding="utf-8", errors="replace").read())
    lines = text.split("\n")
    stacks = brace_contexts(text)
    findings = []
    for start, stmt, ctx in split_statements(lines, stacks):
        if not ctx or ctx[-1] != "func":
            continue
        if declaration_kind(stmt) is not None:
            findings.append((start + 1, stmt.strip()))
    return findings


def main():
    ap = argparse.ArgumentParser(description="检查局部变量是否已初始化")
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
            for ln, stmt in found:
                print("%s:%d  %s" % (rel, ln, stmt))
            total += len(found)
    print()
    print("uninitialized declarations: %d" % total)
    print("RESULT: %s" % ("OK" if total == 0 else "FAIL"))
    sys.exit(0 if total == 0 else 1)


if __name__ == "__main__":
    main()
