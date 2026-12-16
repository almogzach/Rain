#!/usr/bin/env python3
# Rain — checks the factory presets: loudness and distortion (beta 6; beta 7:
# level-matched SDR).
#
#   bash rain/test/build_host.sh render && bash rain/test/build_probes.sh
#   python3 rain/test/preset_check.py [seconds] [--set ...]
#
# For each preset: gated K-weighted loudness (LUFS, BS.1770) of the mix and of
# each lane alone (target: every preset at preset 1's -29.6 LUFS, lanes within
# a few dB of the lead), and the distortion the saturators add: the preset is
# rendered as on the module and again with every saturator linear
# (render_probes --linear); SDR = signal over their difference, after a
# best-fit gain between the two renders, so that a level change is not
# counted as distortion (dB, higher is cleaner; aim >= 54 dB, and on the dry
# path, `--set g:29=0`). Beta 6 counted Overcast's tape level boost (0.2 to
# 1.8 dB) as distortion: beta 5's tape presets read 12-34 dB, but measured
# 37-53 dB level-matched (Lo-fi's TAPE 0.6 did saturate: 28 dB at its
# peaks). Beta 7's tape is unity gain and linear below its threshold.
import subprocess
import sys
import wave

import numpy as np
from scipy.signal import lfilter

RENDER = 'build/rain_test/render'
PROBES = 'build/rain_test/render_probes'
TMP = '/tmp/rain_preset_check_%s.wav'


def load(path):
  w = wave.open(path)
  x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(np.float64)
  return x.reshape(-1, 2) / 32768.0, w.getframerate()


def lufs(x, sr):
  # K-weighting: high shelf (+4 dB above 1.5 kHz) and RLB high-pass.
  from math import tan, pi
  k = tan(pi * 1681.97 / sr); vh = 10 ** (3.99984 / 20); vb = vh ** 0.49967
  q = 0.70718; a0 = 1 + k / q + k * k
  b = [(vh + vb * k / q + k * k) / a0, 2 * (k * k - vh) / a0, (vh - vb * k / q + k * k) / a0]
  a = [1, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0]
  y = lfilter(b, a, x, axis=0)
  k = tan(pi * 38.135 / sr); q = 0.50033; a0 = 1 + k / q + k * k
  y = lfilter([1, -2, 1], [1, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0], y, axis=0)
  block, hop = int(0.4 * sr), int(0.1 * sr)
  z = np.array([np.mean(y[i:i + block] ** 2, axis=0).sum() for i in range(0, len(y) - block, hop)])
  level = -0.691 + 10 * np.log10(z + 1e-15)
  gated = z[level > -70]
  if not len(gated):
    return -99.0
  relative = -0.691 + 10 * np.log10(gated.mean()) - 10
  return -0.691 + 10 * np.log10(z[(level > -70) & (level > relative)].mean())


def render(binary, args, tag):
  path = TMP % tag
  subprocess.run([binary, path] + args, stdout=subprocess.DEVNULL, check=True)
  return load(path)


def sdr(args):
  x, _ = render(PROBES, args, 'a')
  y, _ = render(PROBES, args + ['--linear'], 'b')
  n = min(len(x), len(y))
  x, y = x[:n], y[:n]
  g = np.sum(x * y) / (np.sum(y * y) + 1e-20)
  d = x - g * y
  return 10 * np.log10(np.sum((g * y) ** 2) / (np.sum(d ** 2) + 1e-20))


def main():
  seconds = sys.argv[1] if len(sys.argv) > 1 and not sys.argv[1].startswith('-') else '60'
  extra = [a for a in sys.argv[1:] if a != seconds]
  for n in range(1, 9):
    base = [seconds, '--preset', str(n)] + extra
    mix, sr = render(RENDER, base, 'mix')
    lanes = []
    for lane in range(4):
      solo = base[:]
      for other in range(4):
        if other != lane:
          solo += ['--set', 'l%d:0=0' % other]
      x, _ = render(RENDER, solo, 'lane')
      lanes.append(lufs(x, sr))
    print('preset %d: %6.1f LUFS (lanes %s)  SDR %5.1f dB' % (
        n, lufs(mix, sr), ' '.join('%5.1f' % l for l in lanes), sdr(base)))


if __name__ == '__main__':
  main()
