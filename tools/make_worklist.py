#!/usr/bin/env python3
"""为 check_comments.py 检出的缺失函数生成带参数信息的作业清单。

Joins the missing-function names found by check_comments with the parameter /
return metadata in tools/functions.json, so each entry can be turned into a
notes-description table without re-reading the header manually.
"""
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import check_comments as cc  # noqa: E402


def load_functions():
    d = json.load(open(os.path.join(ROOT, "tools/functions.json"),
                       encoding="utf-8"))
    out = {}
    for item in d["defs"]:
        out.setdefault(item["file"], {})[item["name"]] = item
    return out


def main():
    funcs = load_functions()
    rows = {}
    for dirpath, _, names in os.walk(os.path.join(ROOT, "src")):
        for nm in sorted(names):
            if not nm.endswith((".c", ".h")):
                continue
            path = os.path.join(dirpath, nm)
            rel = os.path.relpath(path, ROOT).replace("\\", "/")
            total, doc, missing, fwd = cc.scan(path)
            if not missing:
                continue
            info = funcs.get(rel, {})
            rows[rel] = []
            for ln, name in missing:
                meta = info.get(name, {})
                params = [p["name"] for p in meta.get("params", []) if p["name"]]
                ret = meta.get("return_type", "?")
                rows[rel].append({"line": ln, "name": name,
                                  "params": params, "ret": ret})
    json.dump(rows, open(os.path.join(ROOT, "tools/_missing_worklist.json"),
                         "w", encoding="utf-8"),
              ensure_ascii=False, indent=1)
    for rel, items in rows.items():
        print("%-46s %3d" % (rel, len(items)))
    print("total files=%d missing=%d" %
          (len(rows), sum(len(v) for v in rows.values())))


if __name__ == "__main__":
    main()
