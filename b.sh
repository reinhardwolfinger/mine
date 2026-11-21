#!/bin/sh
set -eu

cd "$(dirname "$0")"
exec clang -std=c89 -pedantic-errors -Wall -Wextra -Wno-unused-variable -Wno-unused-parameter -Wno-unused-function -fsyntax-only mine.c main.c
