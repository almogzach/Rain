#!/usr/bin/env bash
# Rain for Clouds — builds the firmware and its audio update (WAV).
# Needs arm-none-eabi-gcc (tested with Arm GNU Toolchain 13.2.rel1), make,
# and python3 with numpy.
#
#   git clone https://github.com/almogzach/Rain.git
#   cd Rain && ./build.sh
#
# Output in build/: rain-v<version>.bin (flash image from 0x08008000) and the
# firmware WAV.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
VERSION="$(sed -n 's/^VERSION *= *//p' "$ROOT/firmware/VERSION.mk")"

# Rain builds inside Mutable Instruments' eurorack tree (stmlib, the Clouds
# drivers, the audio bootloader encoder), next to Overcast, whose engines,
# effects, flash layout and tools it shares. Overcast's own eurorack
# submodule is not needed.
cd "$ROOT"
git submodule update --init overcast eurorack
cd "$ROOT/eurorack"
git submodule update --init stmlib stm_audio_bootloader
ln -sfn ../firmware rain
ln -sfn ../overcast/firmware poly4
EXCLUDE="$(git rev-parse --git-path info/exclude)"
for link in rain poly4; do
  grep -qx "$link" "$EXCLUDE" 2>/dev/null || echo "$link" >> "$EXCLUDE"
done

make -f rain/makefile wav
python3 rain/test/main_loop_check.py build/rain/rain.elf
mkdir -p "$ROOT/build"
cp build/rain/rain_final.bin "$ROOT/build/rain-v$VERSION.bin"
cp build/rain/rain.wav "$ROOT/build/Rain v$VERSION firmware.wav"
echo
echo "Built Rain v$VERSION in build/"
