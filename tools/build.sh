#!/usr/bin/env bash
# tools/build.sh — build the POORIA Graphics toolchain binary `bin/por-pgx`.
#
#   1. clone/pin          xpoorib/pooria-language at POORIA_LANGUAGE_REF
#                         into .build/pooria-language (gitignored).
#   2. copy               native/*.c, native/*.h into the checkout's src/,
#                         and src/*.pooria into the checkout's lib/ so the
#                         standard embed.py step makes `use Graphics.`
#                         (and friends) work everywhere without paths.
#   3. patch              tools/patch_language.py (native_find hook +
#                         Makefile sources).
#   4. make               builds the stock CLI with the Graphics natives
#                         linked in; installed as bin/por-pgx.
#
# The software backend needs no system libraries beyond libc/libm.
#
# Usage:  tools/build.sh
#   POORIA_LANGUAGE_REF=<sha>   pin the language revision
#   POORIA_LANGUAGE_REPO=<url>  language repository (default: GitHub)
#   JOBS=<n>                    parallel compile jobs
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

LANGUAGE_REF="${POORIA_LANGUAGE_REF:-b52ee819d0db11346a1edef8ec707cb721896152}"
LANGUAGE_REPO="${POORIA_LANGUAGE_REPO:-https://github.com/xpoorib/pooria-language.git}"
BUILD_DIR="$ROOT/.build/pooria-language"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)}"

log() { printf '[build] %s\n' "$*"; }
die() { printf '[build] ERROR: %s\n' "$*" >&2; exit 1; }

command -v git >/dev/null || die "git is required"
command -v make >/dev/null || die "make is required"
command -v python3 >/dev/null || die "python3 is required"

if [[ ! -d "$BUILD_DIR/.git" ]]; then
  log "cloning pooria-language @ $LANGUAGE_REF"
  mkdir -p "$(dirname "$BUILD_DIR")"
  git clone --quiet "$LANGUAGE_REPO" "$BUILD_DIR"
fi
git -C "$BUILD_DIR" fetch --quiet origin "$LANGUAGE_REF" 2>/dev/null || true
git -C "$BUILD_DIR" checkout --quiet --detach "$LANGUAGE_REF"
git -C "$BUILD_DIR" reset --hard --quiet "$LANGUAGE_REF"
[[ "$(git -C "$BUILD_DIR" rev-parse HEAD)" == "$LANGUAGE_REF" ]] \
  || die "language checkout is not at $LANGUAGE_REF"
log "language: $(git -C "$BUILD_DIR" rev-parse --short HEAD)"

# Copy the Graphics natives and POORIA modules into the disposable
# checkout. These are build-time copies only; the source of truth is
# this repository's native/ and src/ trees.
rm -f "$BUILD_DIR"/src/pgx_*.c "$BUILD_DIR"/src/pgx_*.h
cp "$ROOT"/native/pgx_*.c "$ROOT"/native/pgx_*.h "$ROOT"/native/pgx.h "$BUILD_DIR/src/"
cp "$ROOT"/src/*.pooria "$BUILD_DIR/lib/"

python3 "$ROOT/tools/patch_language.py" "$BUILD_DIR"

PGX_CFLAGS="-std=c11 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -O2 -g -Isrc"
log "compiling por-pgx (JOBS=$JOBS)"
make -C "$BUILD_DIR" clean >/dev/null
make -C "$BUILD_DIR" -j"$JOBS" por CFLAGS="$PGX_CFLAGS" >/dev/null

mkdir -p "$ROOT/bin"
SRC_BIN="$BUILD_DIR/por"
if [[ -f "$SRC_BIN.exe" ]]; then SRC_BIN="$SRC_BIN.exe"; fi
EXE=""
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) EXE=".exe" ;;
esac
TMP="$ROOT/bin/.pooria-pgx.new.$$"
cp "$SRC_BIN" "$TMP"
chmod +x "$TMP"
mv -f "$TMP" "$ROOT/bin/por-pgx$EXE"
"$ROOT/bin/por-pgx$EXE" version
log "built bin/por-pgx$EXE"
