#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root="$PWD"
# Run host regression before spending time on the ARM build.
g++ -std=c++14 -O2 -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer test_multitap.cpp -o /tmp/rings-test-multitap
/tmp/rings-test-multitap
mkdir -p deps vendor_cpp
git clone https://github.com/daisyaudio/libDaisy.git deps/libDaisy
git -C deps/libDaisy submodule update --init --recursive
git clone https://github.com/pichenettes/eurorack.git deps/eurorack
git -C deps/eurorack submodule update --init stmlib
python3 patch_peace.py
for f in deps/eurorack/rings/dsp/*.cc deps/eurorack/rings/resources.cc deps/eurorack/stmlib/dsp/*.cc deps/eurorack/stmlib/utils/random.cc; do
  [[ -f "$f" ]] || continue
  name="${f#deps/eurorack/}"; name="${name//\//_}"; name="${name%.cc}.cpp"
  printf '#include "%s/%s"\n' "$root" "$f" > "vendor_cpp/$name"
done
make -C deps/libDaisy -j4
make -j4 LIBDAISY_DIR="$root/deps/libDaisy" EURORACK="$root/deps/eurorack"
test -s build/Rings-Complete-0.3.0.bin
mkdir -p livraison
cp build/Rings-Complete-0.3.0.bin livraison/
{ arm-none-eabi-g++ --version; git -C deps/libDaisy rev-parse HEAD; git -C deps/eurorack rev-parse HEAD; git -C deps/eurorack/stmlib rev-parse HEAD; } > livraison/BUILD.txt
( cd livraison; sha256sum *.bin > SHA256.txt )
