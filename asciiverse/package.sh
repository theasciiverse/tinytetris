#!/bin/sh
# Builds tinytetris with the Asciiverse changes and packs
# dist/tinytetris-<target>.tar.gz (.zip for Windows) for av: the program at
# the top, with LICENSE, README.md and PATCHES.md.
#
#   CXX=c++ CURSES_LIBS=-lncursesw asciiverse/package.sh x86_64-unknown-linux-musl
#
# CXX, CXXFLAGS, LDFLAGS, CPPFLAGS and CURSES_LIBS as usual.
set -eu
cd "$(dirname "$0")/.."
target="$1"
case "$target" in *windows*) exe=.exe ;; *) exe= ;; esac
${CXX:-c++} ${CXXFLAGS:--O2} ${CPPFLAGS:-} -std=c++11 -Wall ${LDFLAGS:-} \
  -o "tinytetris$exe" tinytetris-commented.cpp ${CURSES_LIBS:--lncursesw}
stage=stage/tinytetris
rm -rf "$stage" && mkdir -p "$stage" dist
cp "tinytetris$exe" LICENSE README.md PATCHES.md "$stage/"
if [ -n "$exe" ]; then
  (cd "$stage" && zip -qr "../../dist/tinytetris-$target.zip" .)
else
  tar -czf "dist/tinytetris-$target.tar.gz" -C "$stage" .
fi
ls dist
