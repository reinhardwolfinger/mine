#!/bin/sh
set -eu

cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
exec x86_64-w64-mingw32-gcc -std=c89 -pedantic-errors -Wall -Wextra \
  -Wno-unused-variable -Wno-unused-parameter -Wno-unused-function \
  -DUNICODE -D_UNICODE -municode -mwindows mine.c minewnd.c -o mine.exe "$@"
