#!/bin/sh
set -eu

cd "$(dirname "$0")"
exec clang -std=c89 -pedantic-errors -Wall -Wextra -fsyntax-only mine.c
