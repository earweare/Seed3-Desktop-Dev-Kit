#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
bash tests/run.sh
bash standalone/build.sh
bash rings/build.sh
(cd livraison; if command -v sha256sum >/dev/null; then sha256sum *.bin; else shasum -a 256 *.bin; fi > SHA256.txt)
