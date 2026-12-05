#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
work=$(mktemp -d "${TMPDIR:-/tmp}/oli-test.XXXXXX")
trap 'rm -rf "$work"' EXIT
for name in test test_dynamic; do
  g++ -std=c++14 -O2 -Wall -Wextra "$name.cpp" -o "$work/$name"
  "$work/$name"
done
