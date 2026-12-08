#!/bin/sh
set -e
cd "$(dirname "$0")"
git ls-files -z '*.c' '*.h' ':!build' ':!examples' ':!include' ':!tests' ':!win32' | xargs -0 -P "$(nproc)" clang-format -style=file -i
