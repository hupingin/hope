#!/usr/bin/env python3
"""Audit that independently-callable functions have dummy unit tests.

对每个"可独立调用"的导出函数（base/types/dom/pixmap/raster/html/css 纯函数），
检查其名字是否在 tests/*.c 中被引用。需要引擎/JS/DOM 上下文的函数由
examples/*.html 断言页覆盖，单独列出而不计入缺口。

Usage: python docs/test_coverage_audit.py [--verbose]
Exit code 0 when every audited function is referenced by a test.
"""
import glob
import os
import re
import sys

# Modules whose exported functions are callable without an engine context and
# therefore must have a C dummy unit test.
AUDIT_HEADERS = [
    "src/base/hpe_util.h",
    "src/base/hpe_types.h",
    "src/dom/hpe_dom.h",
    "src/render/hpe_pixmap.h",
    "src/render/hpe_raster.h",
    "src/html/hpe_html.h",
    "src/html/hpe_encoding.h",
]

# Functions that take an engine/JS/layout/paint context; covered by HTML pages.
CONTEXT_MARKERS = ("HpeEngine", "HpeJs", "HpeBox", "HpeStyle ", "HpeStylesheet",
                   "HpeDomNode *root", "HpePixmap *pm, HpeDomNode")


def header_functions(path):
    src = open(path, encoding="utf-8", errors="replace").read()
    # Doxygen blocks then a declaration ending in ';'
    out = []
    for line in src.splitlines():
        if "typedef" in line:  # skip function-pointer typedefs like `typedef void (*Fn)(...)`
            continue
        m = re.match(r'^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\(', line)
        if not m:
            continue
        name = m.group(1)
        if name not in out and not name.startswith("HPE_") and name != "void":
            out.append(name)
    return out


def test_text():
    text = ""
    for p in glob.glob("tests/*.c"):
        text += open(p, encoding="utf-8", errors="replace").read()
    return text


def main():
    verbose = "--verbose" in sys.argv
    tests = test_text()
    total = 0
    covered = 0
    missing = []
    for h in AUDIT_HEADERS:
        if not os.path.exists(h):
            continue
        for fn in header_functions(h):
            total += 1
            if re.search(r'\b' + re.escape(fn) + r'\s*\(', tests):
                covered += 1
            else:
                missing.append((h, fn))
    print("audited independent functions: %d" % total)
    print("covered by C dummy tests:      %d" % covered)
    print("missing:                       %d" % len(missing))
    for h, fn in missing:
        print("  MISSING  %-28s %s" % (fn, h))
    if verbose:
        print("\nContext-dependent functions are covered by examples/*.html pages:")
        print("  transition/animation/form/css-vars/sel-api/details-dialog/canvas/")
        print("  scroll-nav/dom-traversal/observer-fullscreen.html")
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
