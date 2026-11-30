#!/usr/bin/env python3
"""恢复被 Doxygen 管线误替换的模块分节注释。

doxy_apply.py 把函数上方「带文字」的旧式块注释当作 legacy 注释整体替换，
导致 `/* ---- registry ---- */` 这类分节标记丢失。本脚本从 HEAD 版本读出
这些分节注释，按其后紧跟的函数名重新插回到该函数的 Doxygen 块上方。

用法 / Usage:
    python tools/restore_sections.py --dry   # 仅打印计划
    python tools/restore_sections.py         # 实际写入
"""
import argparse
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import check_comments as cc  # noqa: E402

SECTION_LINE = re.compile(r'^\s*/\*\s*-{2,}.*-{2,}\s*\*/\s*$')


def git_show(path):
    """返回 HEAD 版本文件内容，不存在则 None。"""
    try:
        out = subprocess.run(["git", "show", "HEAD:" + path], cwd=ROOT,
                             capture_output=True, text=True, encoding="utf-8")
        return out.stdout if out.returncode == 0 else None
    except Exception:
        return None


def sections_of(text):
    """返回 [(分节注释原文, 其后第一个函数名)]。"""
    lines = text.split("\n")
    res = []
    i = 0
    while i < len(lines):
        if SECTION_LINE.match(lines[i]):
            comment = lines[i].strip()
            j = i + 1
            name = None
            while j < len(lines):
                s = lines[j].strip()
                if s == "" or s.startswith("/*") or s.startswith("*"):
                    j += 1
                    continue
                cand = cc.signature_name(s + (" " if s.endswith(
                    ("(", ",")) else ""))
                if cand is None and "(" in s:
                    cand = cc.signature_name(s)
                if cand and "{[" not in cand:
                    name = cand
                break
            if name:
                res.append((comment, name))
            i = j + 1
        else:
            i += 1
    return res


def drop_sections(lines):
    """删除所有已有的分节注释行（便于按正确位置重建），并压缩多余空行。"""
    out = [ln for ln in lines if not SECTION_LINE.match(ln)]
    return out


def insert_section(lines, comment, fname):
    """把分节注释插到函数注释块（含 Doxygen 块）之上，返回是否成功。"""
    for i, ln in enumerate(lines):
        s = ln.strip()
        if cc.signature_name(s + (" " if s.endswith(("(", ",")) else "")) == fname \
                or (fname in s and "(" in s and not s.startswith("/*")
                    and not s.startswith("*")):
            k = i
            # 向上跳过空行与紧邻的注释行（含 Doxygen 块 / 其它分节注释）
            while k - 1 >= 0:
                prev = lines[k - 1].strip()
                if prev == "" or prev.startswith(("/*", "*")):
                    k -= 1
                else:
                    break
            lines.insert(k, comment)
            lines.insert(k + 1, "")
            return True
    return False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dry", action="store_true")
    args = ap.parse_args()

    missing = __import__("json").load(open(
        os.path.join(ROOT, "tools/_missing_worklist.json"), encoding="utf-8"))
    targets = sorted(set(missing.keys()))
    restored = 0
    for rel in targets:
        head = git_show(rel)
        if head is None:
            continue
        secs = sections_of(head)
        if not secs:
            continue
        path = os.path.join(ROOT, rel)
        cur = open(path, encoding="utf-8").read().split("\n")
        # 幂等：先清掉已插入的分节行，再按正确位置重建
        cur = drop_sections(cur)
        for comment, fname in secs:
            if insert_section(cur, comment, fname):
                restored += 1
                print("  + %-40s %s -> %s" % (rel, comment[:40], fname))
            else:
                print("  ? %-40s %s -> %s (找不到函数)" % (rel, comment[:40], fname))
        if not args.dry:
            open(path, "w", encoding="utf-8", newline="\n").write("\n".join(cur))
    print("restored=%d%s" % (restored, " (dry)" if args.dry else ""))


if __name__ == "__main__":
    main()
