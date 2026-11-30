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
    """产出 (行号, 语句文本, 终止行花括号上下文)。

    以 `;` 切分语句。`{` / `}` 作为边界并丢弃当前累积片段，这样函数签名行
    （`foo(...)` 后跟 `{`）不会与函数体首条声明粘连；但**初始化列表**
    （`= {a, b}`）里的花括号属于语句本身，必须保留，否则定义语句会被截断。

    Yield (line, statement text, brace context at the terminating `;`).
    `{` / `}` end the pending fragment so a function signature never merges with
    the body's first declaration, but braces introduced by `=` (initialiser
    lists) are part of the statement and are kept.
    """
    out = []
    cur = ""
    cur_start = 0
    init_depth = 0
    last_significant = ""  # 最近一个非空白字符，用于判断 `{` 是否为初始化列表
    for i, ln in enumerate(lines):
        ctx = stacks[i] if i < len(stacks) else []
        for ch in ln:
            if ch == ";":
                if cur.strip():
                    out.append((cur_start, cur.strip(), ctx))
                cur = ""
                init_depth = 0
                last_significant = ""
            elif ch == "{":
                if init_depth > 0 or last_significant in ("=", ","):
                    init_depth += 1
                    cur += ch
                else:
                    cur = ""
                last_significant = ch
            elif ch == "}":
                if init_depth > 0:
                    init_depth -= 1
                    cur += ch
                last_significant = ch
            elif ch.isspace():
                if cur:
                    cur += " "
                continue
            else:
                if not cur:
                    cur_start = i
                cur += ch
                last_significant = ch
    return out


def split_top_commas(s):
    """按顶层逗号拆分（括号/方括号/花括号内的逗号不算）。"""
    parts = []
    depth = 0
    cur = ""
    for ch in s:
        if ch in "[({":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(cur)
            cur = ""
        else:
            cur += ch
    parts.append(cur)
    return parts


def has_top_initializer(decl):
    """声明符是否在顶层带 `=`（数组/初始化列表内的 `=` 不算）。"""
    depth = 0
    for ch in decl:
        if ch in "[({":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        elif ch == "=" and depth == 0:
            return True
    return False


def strip_top_initializer(decl):
    """去掉声明符顶层的 `= ...` 部分，只留「*? 标识符 (数组)?」。"""
    depth = 0
    for i, ch in enumerate(decl):
        if ch in "[({":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        elif ch == "=" and depth == 0:
            return decl[:i].strip()
    return decl.strip()


def parse_declaration(body):
    """把声明语句解析为 (类型前缀文本, [声明符文本...])；不是声明返回 None。

    Parse a declaration into (type prefix, [declarator texts]); None when the
    statement is not a declaration. Handles partially-initialised lists such as
    `int y, ymin = 0x7fffffff, ymax = -0x7fffffff;`.
    """
    if "(" in body or ")" in body:
        return None
    if any(body.startswith(k + " ") or body == k for k in KEYWORDS_STMT):
        return None
    parts = split_top_commas(body)
    first = parts[0]
    words = list(re.finditer(r'[A-Za-z_]\w*', first))
    if len(words) < 2:
        return None
    idx = 0
    prev = None
    last_end = 0
    while idx < len(words) and is_type_token(words[idx].group(0), prev):
        prev = words[idx].group(0)
        last_end = words[idx].end()
        idx += 1
    if idx == 0 or idx >= len(words):
        return None
    type_prefix = first[:last_end].strip()
    decl0 = first[last_end:].strip()
    decls = [decl0] + [p.strip() for p in parts[1:]]
    if not all(decls):
        return None
    # 每个声明符必须是「*? 标识符 (数组)? (= ...)?」
    for d in decls:
        head = strip_top_initializer(d)
        if not re.match(r'^(\*\s*)*[A-Za-z_]\w*(\s*\[[^\]]*\])*$', head):
            return None
    return type_prefix, decls


def declaration_kind(stmt):
    """若语句存在「未初始化的声明符」，返回 (类型前缀, [缺初值的声明符])；否则 None。"""
    body = stmt.strip()
    if body.endswith(";"):
        body = body[:-1].strip()
    if not body:
        return None
    parsed = parse_declaration(body)
    if parsed is None:
        return None
    type_prefix, decls = parsed
    missing = [d for d in decls if not has_top_initializer(d)]
    if not missing:
        return None
    return type_prefix, missing


def strip_comments_for_init(text):
    """把注释块标记也一并抹成空白，只留代码。

    check_comments 需要保留 `/**` / `*/` 标记，但语句扫描不需要——残留的
    `*/` 会被当作普通字符累积进语句文本，干扰声明识别。

    Blank out the comment delimiters too; only code remains.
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
                out.append("  ")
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
            out.append("  ")
            i += 2
            continue
        out.append(c)
        i += 1
    return "".join(out)


def scan(path):
    """返回该文件未初始化声明列表 [(行号, 语句)]。"""
    text = strip_comments_for_init(
        open(path, encoding="utf-8", errors="replace").read())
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
