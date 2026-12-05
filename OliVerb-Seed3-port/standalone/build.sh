#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."; root="$PWD"
mkdir -p deps livraison
if [[ ! -d deps/libDaisy/.git ]]; then git clone --recursive https://github.com/daisyaudio/libDaisy.git deps/libDaisy; fi
git -C deps/libDaisy submodule update --init --recursive
make -C deps/libDaisy -j4
make -C standalone -j4 LIBDAISY_DIR="$root/deps/libDaisy"
cp standalone/build/OliVerb-Standalone-0.1.0.bin livraison/
