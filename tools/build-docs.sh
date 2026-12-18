#!/bin/bash
# Build the documentation of pyswisseph3 with Sphinx for
# https://www.astro.com/swisseph/bindings/python/ (brief of se3work,
# /home/se3work/doc/binding_docs_brief.md, decisions of Alois 18-dec-2026).
#
# Usage: tools/build-docs.sh OUTDIR [SRCDIR]
#   OUTDIR  e.g. /wwd/swisseph/bindings/python (its content is replaced)
#   SRCDIR  source tree to document, default: the tree of this script;
#           at a release the release clone at the release tag, e.g.
#           tools/build-docs.sh /wwd/swisseph/bindings/python /home/projects/pyhome/pyswisseph3
#   PYTHON  a Python with setuptools, sphinx and myst-parser and a C
#           compiler for the module (default: python3)
#
# - Refuses if SRCDIR is not exactly at a tag or has local changes
#   (no documentation of unreleased states); FORCE=1 overrides this for a
#   preview Alois asked for.
# - The module is built from a copy of SRCDIR in a temporary directory,
#   so SRCDIR is not changed; Sphinx documents that build.
# - Every page starts with the standard bar of the bindings, with version,
#   tag and the link to /swisseph/bindings/ (docs/_templates/layout.html).
# - Pages end in .htm; OUTDIR/index.htm is the start page. All links are
#   relative, so the output works under any base path.
# - OUTDIR must be empty, new, or an earlier output of this script
#   (marker file .build-docs-pyswisseph3); then its content is replaced.
set -e
OUT="$1"
SRC="${2:-$(cd "$(dirname "$0")/.." && pwd)}"
PY="${PYTHON:-python3}"
if [ -z "$OUT" ]; then
  echo "usage: $0 OUTDIR [SRCDIR]" >&2
  exit 1
fi
SRC=$(cd "$SRC" && pwd)
if [ ! -f "$SRC/pyswisseph3.c" ] || [ ! -f "$SRC/libswe/swephexp.h" ] || [ ! -f "$SRC/docs/conf.py" ]; then
  echo "$SRC is not a pyswisseph3 tree with the submodule libswe" >&2
  exit 1
fi
TAG=$(git -C "$SRC" describe --tags --exact-match 2>/dev/null || true)
DIRTY=$(git -C "$SRC" status --porcelain --untracked-files=no)
if [ "$FORCE" != 1 ]; then
  if [ -z "$TAG" ]; then
    echo "$SRC is not at a release tag ($(git -C "$SRC" log --oneline -1)); aborting" >&2
    exit 1
  fi
  if [ -n "$DIRTY" ]; then
    echo "$SRC has local changes; aborting" >&2
    exit 1
  fi
fi
if [ -z "$TAG" ] || [ -n "$DIRTY" ]; then
  # preview of an unreleased state: say so in the bar of every page
  TAG="not released: $(git -C "$SRC" describe --tags --always)${DIRTY:+ with changes}"
fi
if [ -e "$OUT" ] && [ -n "$(ls -A "$OUT")" ] && [ ! -f "$OUT/.build-docs-pyswisseph3" ]; then
  echo "$OUT is not empty and not an earlier output of this script; aborting" >&2
  exit 1
fi
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
# a copy of the tree (with the submodule libswe), the module built in place
rsync -a --exclude .git --exclude build --exclude '*.so' --exclude '*.pyd' \
  "$SRC/" "$WORK/src/"
(cd "$WORK/src" && "$PY" setup.py -q build_ext --inplace > "$WORK/build.log" 2>&1) || {
  cat "$WORK/build.log" >&2; exit 1; }
(cd "$WORK/src" && PYSWE3_DOCS_TAG="$TAG" "$PY" -m sphinx -q -W -b html -d "$WORK/doctrees" docs "$WORK/html")
# no page sources on the web site (html_copy_source = False leaves the folder)
rm -rf "$WORK/html/_sources" "$WORK/html/.buildinfo"
# the top address shows index.htm
printf 'DirectoryIndex index.htm index.html\n' > "$WORK/html/.htaccess"
touch "$WORK/html/.build-docs-pyswisseph3"
mkdir -p "$OUT"
rsync -a --delete "$WORK/html/" "$OUT/"
VERSION=$(cd "$WORK/src" && "$PY" -c 'import swisseph3; print(swisseph3.__release__)')
echo "built pyswisseph3 $VERSION ($TAG) from $SRC into $OUT"
echo "size: $(du -sh --apparent-size "$OUT" | cut -f1), files: $(find "$OUT" -type f | wc -l)"
