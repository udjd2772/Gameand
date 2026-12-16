#!/usr/bin/env python3
"""Require cumulative documentation for every engineering source change."""
import os, subprocess, sys
base=os.environ.get("DOCS_BASE_SHA","")
head=os.environ.get("DOCS_HEAD_SHA","HEAD")
if not base or set(base)=={"0"}:
    print("No usable base SHA (initial push); documentation diff gate skipped.")
    sys.exit(0)
changed=subprocess.check_output(["git","diff","--name-only",f"{base}...{head}"],text=True).splitlines()
engineering=[p for p in changed if p.startswith(("source/","tests/","scripts/",".github/workflows/")) or p=="CMakeLists.txt"]
if not engineering:
    print("No engineering files changed; documentation gate not required.")
    sys.exit(0)
required={"docs/DEVELOPMENT_LOG.md","docs/STATUS.md"}
missing=sorted(required-set(changed))
if missing:
    print("DOCUMENTATION POLICY FAILED")
    print("Engineering changes:",*engineering,sep="\n  ")
    print("Missing mandatory cumulative records:",*missing,sep="\n  ")
    sys.exit(1)
print(f"Documentation policy passed: {len(engineering)} engineering file(s), both cumulative records updated.")
