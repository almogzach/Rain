#!/usr/bin/env bash
# Builds the renderer with the saturator probes (POLY4_PROBES): `render
# out.wav ... --linear` then renders with every saturator linear. Compare it
# with a normal render of the same settings to measure distortion
# (tools/distortion.py). Usage (from the eurorack root):
#   bash rain/test/build_probes.sh
set -euo pipefail
mkdir -p build/rain_test
g++ -std=gnu++11 -O2 -g -DTEST -DPOLY4_PROBES -Wall -Werror -Wno-unused-local-typedefs -I. \
  -o build/rain_test/render_probes \
  rain/test/render.cc \
  rain/generator.cc rain/state.cc rain/presets.cc rain/settings.cc rain/controls.cc rain/ui.cc \
  rain/dsp/lane.cc rain/dsp/rain_banks.cc rain/dsp/rain_processor.cc \
  poly4/config.cc poly4/resources.cc \
  rain/dsp/rain_tape_delay.cc rain/dsp/rain_plate_reverb.cc \
  poly4/dsp/dx/algorithms.cc poly4/dsp/dx/dx_units.cc poly4/dsp/dx/dx_banks.cc \
  stmlib/dsp/units.cc stmlib/utils/random.cc
echo "built build/rain_test/render_probes"
