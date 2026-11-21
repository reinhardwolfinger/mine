#!/bin/sh
set -eu

cd "$(dirname "$0")"
build_dir=$(mktemp -d)
trap 'rm -f "$build_dir/cell-test"; rmdir "$build_dir"' EXIT

clang -std=c89 -pedantic-errors -Wall -Wextra mine.c main.c -o "$build_dir/cell-test"
"$build_dir/cell-test"
