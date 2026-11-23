#!/bin/sh
set -eu

cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
build_dir=$(mktemp -d)
trap 'rm -f "$build_dir/minewnd.o"; rmdir "$build_dir"' EXIT

x86_64-w64-mingw32-windres minewnd.rc -O coff -o "$build_dir/minewnd.o"
x86_64-w64-mingw32-gcc -std=c89 -pedantic-errors -Wall -Wextra \
  -Wno-unused-variable -Wno-unused-parameter -Wno-unused-function \
  -DUNICODE -D_UNICODE -municode -mwindows mine.c minewnd.c \
  "$build_dir/minewnd.o" -o mine.exe "$@"
