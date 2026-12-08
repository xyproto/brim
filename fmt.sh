#!/bin/sh
set -e
cd "$(dirname "$0")"
git ls-files -z '*.c' '*.h' | xargs -0 -P "$(nproc)" clang-format -style=file -i
