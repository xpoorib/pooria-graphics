#!/usr/bin/env python3
"""Apply the POORIA Graphics native hook to a pinned POORIA language checkout.

The hook is intentionally tiny and reviewable (the same shape as the
pooria-ui integration):

  1. src/natives.c  — include pgx_native.h and consult pgx_native_find()
                      first inside native_find(), so the pgx_* natives join
                      the existing registry without touching its table.
  2. Makefile       — compile native/pgx_*.c (copied to src/ by
                      tools/build.sh) into the runtime.

Everything else lives in this repository; the language checkout stays
byte-identical to upstream apart from these two reviewable hunks.
"""
from pathlib import Path
import glob
import sys

if len(sys.argv) != 2:
    raise SystemExit("usage: patch_language.py <pooria-language-checkout>")

root = Path(sys.argv[1])
native = root / "src" / "natives.c"
makefile = root / "Makefile"

s = native.read_text()
if "pgx_native.h" not in s:
    anchor = '#include "portable.h"'
    if anchor not in s:
        raise SystemExit("unexpected POORIA natives.c (no portable.h include); "
                         "update tools/patch_language.py")
    s = s.replace(anchor, '#include "portable.h"\n#include "pgx_native.h"', 1)
if "pgx_native_find(name)" not in s:
    old = """const NativeEntry *native_find(const char *name) {
  for (int i = 0; TABLE[i].name; i++)"""
    new = """const NativeEntry *native_find(const char *name) {
  const NativeEntry *pgx = pgx_native_find(name);
  if (pgx) return pgx;
  for (int i = 0; TABLE[i].name; i++)"""
    if old not in s:
        raise SystemExit("unexpected POORIA native_find(); "
                         "update tools/patch_language.py")
    s = s.replace(old, new, 1)
native.write_text(s)

pgx_srcs = sorted(Path(p).name for p in glob.glob(str(root / "src" / "pgx_*.c")))
if not pgx_srcs:
    raise SystemExit("no src/pgx_*.c files in the checkout; "
                     "run tools/build.sh (it copies native/ first)")

m = makefile.read_text()
if "pgx_native.c" not in m:
    old = "CORE_SRC = src/common.c"
    if old not in m:
        raise SystemExit("unexpected POORIA Makefile; "
                         "update tools/patch_language.py")
    inserted = "CORE_SRC = " + " ".join("src/" + n for n in pgx_srcs) + " \\\n           src/common.c"
    m = m.replace(old, inserted, 1)
makefile.write_text(m)
print(f"patched POORIA runtime for POORIA Graphics at {root} "
      f"({len(pgx_srcs)} pgx sources)")
