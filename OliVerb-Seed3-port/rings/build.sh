#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."; root="$PWD"
mkdir -p livraison
work=$(mktemp -d "${TMPDIR:-/tmp}/rings-oliverb.XXXXXX")
trap 'rm -rf "$work"' EXIT
git clone --branch rings-complete-build https://github.com/earweare/Seed3-Desktop-Dev-Kit.git "$work/desktop"
git -C "$work/desktop" checkout --detach de62a788d403d24ba567d7cf8ef9582f5b4c2860
python3 rings/patch.py "$work/desktop"
bash "$work/desktop/rings-complete/build.sh"
cp "$work/desktop/rings-complete/livraison/Rings-OliVerb-0.1.0.bin" livraison/
