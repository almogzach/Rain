#!/usr/bin/env python3
# Rain — regenerates rain/dsp/rain_tape_delay.cc, rain_plate_reverb.cc and
# rain_chorus.h from Overcast's effects. Run from the eurorack root (after
# ./build.sh has linked rain/ and poly4/ there):
#   python3 rain/tools/fork_effects.py
#
# The DSP is Overcast's, with one change (beta 12): each effect's own low cut
# never goes below a floor. Overcast leaves it at 20 Hz up to noon on TONE, so
# with four lanes the bass piled up in the tails. Right of noon TONE works as
# before once its low cut is above the floor. The classes keep Overcast's names
# (and chorus.h its include guard): Rain links these instead of Overcast's.
REVERB_FLOOR = '180.0f'
DELAY_FLOOR = '120.0f'
CHORUS_FLOOR = '120.0f'
NOTE = '''// Generated from poly4/dsp/%s by rain/tools/fork_effects.py: the
// same DSP, with a low cut that never goes below a floor. Do not edit: change
// the generator and run it again.

'''


def fork(src, dst, subs):
  body = open('poly4/dsp/' + src).read()
  for old, new in subs:
    assert body.count(old) == 1, (src, old, body.count(old))
    body = body.replace(old, new)
  open('rain/dsp/' + dst, 'w').write(NOTE % src + body)


fork('plate_reverb.cc', 'rain_plate_reverb.cc', [
    ('  // Low cut: 2-pole (Butterworth) high-pass, 20 .. 600 Hz.\n  float low_cut_f = (p.tone > 0.5f\n'
     '      ? ExpMap((p.tone - 0.5f) * 2.0f, 20.0f, 600.0f) : 20.0f) / kSampleRate;\n',
     '  // Low cut: 2-pole (Butterworth) high-pass, floor .. 600 Hz.\n  float low_cut_f = p.tone > 0.5f\n'
     '      ? ExpMap((p.tone - 0.5f) * 2.0f, 20.0f, 600.0f) : 20.0f;\n'
     '  if (low_cut_f < %s) low_cut_f = %s;\n  low_cut_f /= kSampleRate;\n' % (REVERB_FLOOR, REVERB_FLOOR))])
fork('tape_delay.cc', 'rain_tape_delay.cc', [
    ('    hp_hz = ExpMap((tone - 0.52f) / 0.48f, 20.0f, 700.0f);\n  }\n',
     '    hp_hz = ExpMap((tone - 0.52f) / 0.48f, 20.0f, 700.0f);\n  }\n'
     '  if (hp_hz < %s) hp_hz = %s;\n' % (DELAY_FLOOR, DELAY_FLOOR))])
fork('chorus.h', 'rain_chorus.h', [
    ('      hp_hz = ExpMap((p.tone - 0.52f) / 0.48f, 20.0f, 800.0f);\n    }\n',
     '      hp_hz = ExpMap((p.tone - 0.52f) / 0.48f, 20.0f, 800.0f);\n    }\n'
     '    if (hp_hz < %s) hp_hz = %s;\n' % (CHORUS_FLOOR, CHORUS_FLOOR))])
