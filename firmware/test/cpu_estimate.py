#!/usr/bin/env python3
# Rain — CPU load estimate of the real ARM code (Cortex-M4 @ 168 MHz), with
# Overcast's emulator model (poly4/test/cpu_estimate.py: instruction timings
# plus the flash accelerator). Usage, from the eurorack root:
#   python3 rain/test/cpu_estimate.py $PWD/build/rain_bench/bench.elf
import os
import sys

# Lexical path (normpath), so it goes through the eurorack/rain link to
# eurorack/poly4 rather than following the link first.
sys.path.insert(0, os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'poly4', 'test')))
import cpu_estimate as est  # noqa: E402

SCENARIOS = [
  ('silence (effects only)', (8, 0, 4, 128)),
  ('silence, heavy FX', (8, 0, 4, 0x100 | 128)),
  ('1 lane DX7 E.PIANO 1', (8, -1, 4, 128)),
  ('1 lane DX7 BORON A', (6, -1, 172, 128)),
  ('1 lane Organ full', (1, -1, 255, 255)),
  ('1 lane Choir', (2, -1, 128, 255)),
  ('1 lane Strings', (0, -1, 255, 255)),
  ('1 lane FM', (3, -1, 160, 255)),
  # name, (sound, every, timbre, extra)
  ('factory lanes, generator, every step', (12, 0, 0, 0x200 | 128)),
  ('4 x Strings, new notes every 20 ms', (0, 20, 255, 255)),
  ('4 x Organ full + rotary fast', (1, 20, 255, 255)),
  ('4 x Choir', (2, 20, 128, 255)),
  ('4 x FM pad, grit', (3, 20, 160, 255)),
  ('4 x DX7 E.PIANO 1', (8, 20, 4, 128)),
  ('4 x DX7 BORON A (heaviest)', (6, 20, 172, 128)),
  ('4 x DX7 BORON A, strike every block, heavy FX', (6, 1, 172, 0x100 | 128)),
  ('4 x Organ full, heavy FX', (1, 20, 255, 0x100 | 255)),
  ('4 x FM pad grit, heavy FX', (3, 20, 160, 0x100 | 255)),
]


# Factory presets: as programmed, then with a note forced on every lane every
# 20 ms (their sounds and effects, all four lanes busy).
PRESETS = []
for n, name in enumerate(['Rain', 'Kyoto', 'Glass Cathedral', 'Berlin', 'Desert',
                          'Reverse Dreams', 'Chamber', 'Lo-fi Sunday']):
  PRESETS.append(('preset %d %s' % (n + 1, name), (n, 0, 0, 0x400)))
  PRESETS.append(('preset %d %s, every lane every 20 ms' % (n + 1, name), (n, 20, 0, 0x400)))


def main():
  global SCENARIOS
  if '--presets' in sys.argv:
    SCENARIOS = PRESETS
  elif '--all' in sys.argv:
    SCENARIOS = SCENARIOS + PRESETS
  sym = est.symbols()
  uc = est.load()
  model = est.Model()
  uc.hook_add(est.UC_HOOK_CODE, lambda u, a, s, d: model.cost(u, a, s))
  uc.hook_add(est.UC_HOOK_MEM_READ, model.mem_read)
  est.call(uc, sym['bench_init'])
  worst = 0.0
  print('%-48s %9s %9s %7s' % ('scenario (2 voices sounding on every lane)', 'instr/blk', 'cycles', 'CPU'))
  for name, (sound, every, timbre, extra) in SCENARIOS:
    for blocks, measure in ((80, False), (8, True)):
      model.reset()
      model.active = measure
      est.run(uc, sym['bench_run'], (sound, every, timbre, blocks, extra))
    model.active = False
    per_block = model.cycles / 8
    load = per_block / est.BUDGET
    worst = max(worst, load)
    print('%-48s %9d %9d %6.1f%%' % (name, model.instructions // 8, per_block, 100 * load))
  print('\nworst case: %.1f%% of the 168,000-cycle budget per 1 ms block' % (100 * worst))


if __name__ == '__main__':
  main()
