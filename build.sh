#!/usr/bin/env bash
# Rain for Clouds — builds the firmware and its audio update (WAV).
# Needs arm-none-eabi-gcc (tested with Arm GNU Toolchain 13.2.rel1), make,
# and python3 with numpy.
#
#   git clone https://github.com/almogzach/Rain.git
#   cd Rain && ./build.sh
#
# Output in build/: rain-v<version>.bin (flash image from 0x08008000) and the
# firmware WAV, plus the dual-boot image and WAV (Overcast + Rain).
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

# 1. Rain alone (slot A, replaces whatever is on the module).
make -f rain/makefile wav
mkdir -p "$ROOT/build"
cp build/rain/rain_final.bin "$ROOT/build/rain-v$VERSION.bin"
cp build/rain/rain.wav "$ROOT/build/Rain v$VERSION firmware.wav"

# 2. Dual boot: Overcast in slot A, Rain in slot B (0x08040000), one WAV.
#    MODE + LOAD held 3 s switches between them (see firmware/DESIGN.md).
OVERCAST_VERSION="$(sed -n 's/^VERSION *= *//p' "$ROOT/overcast/firmware/VERSION.mk")"
make -f poly4/makefile build/poly4/poly4_final.bin
make -f rain/makefile SLOT=B build/rain_b/rain_b_final.bin
DUAL="Overcast v$OVERCAST_VERSION + Rain v$VERSION dual boot"
python3 rain/tools/make_dual.py build/poly4/poly4_final.bin \
    build/rain_b/rain_b_final.bin "$ROOT/build/$DUAL.bin" \
    build/rain/rain_final.bin
python3 poly4/tools/qpsk_wav_encoder.py \
    -t stm32f4 -s 48000 -b 12000 -c 6000 -p 256 \
    -o "$ROOT/build/$DUAL.wav" "$ROOT/build/$DUAL.bin"
echo
echo "Built Rain v$VERSION and \"$DUAL\" in build/"
