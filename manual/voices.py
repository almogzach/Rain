#!/usr/bin/env python3
# Writes voices.json: the 32 voice names of each DX7 bank (sounds 5 to 13), as
# stored in the .syx files the firmware is built from. Needs the overcast
# submodule. Run after changing a bank:  python3 voices.py
import glob, json, os, re
HERE = os.path.dirname(os.path.abspath(__file__))
OVERCAST = os.path.join(HERE, '..', 'overcast', 'firmware', 'dsp', 'dx', 'banks')
RAIN = os.path.join(HERE, '..', 'firmware', 'dsp', 'banks')

def names(path):
    d = open(path, 'rb').read()
    assert len(d) == 4104, path
    out = []
    for v in range(32):
        raw = d[6 + 128 * v + 118:6 + 128 * v + 128].decode('ascii', 'replace')
        out.append(re.sub(r' +', ' ', raw).strip())
    return out

# In the firmware's order (overcast/firmware/tools/gen_dx_banks.py).
overcast = [os.path.join(OVERCAST, f + '.syx') for f in (
    'plaits_1_bass_synth', 'plaits_2_keys_percussion', 'plaits_3_organ_pads_strings',
    'overcast_4_orchestra', 'overcast_5_keys')]
rain = sorted(glob.glob(os.path.join(RAIN, '*.syx')))
assert len(rain) == 4, rain
json.dump([names(f) for f in overcast + rain], open(os.path.join(HERE, 'voices.json'), 'w'), indent=0)
for f in overcast + rain:
    print(os.path.basename(f))
