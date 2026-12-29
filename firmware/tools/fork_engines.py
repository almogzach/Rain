#!/usr/bin/env python3
# Rain — regenerates rain/dsp/lane_engines.h from Overcast's
# poly4/dsp/engines.h. Run from the eurorack root (after ./build.sh has
# linked rain/ and poly4/ there):
#   python3 rain/tools/fork_engines.py
#
# The DSP is Overcast's, with three mechanical changes for a lane:
#  - kLaneVoices voices instead of four chord voices;
#  - the ensemble / rotary stage moves out of Render() into PostProcess(),
#    which the lane calls after its (mono) Juno filter;
#  - the Choir's formant bank runs on one channel (a lane's voice is mono
#    until it is panned): the same formants, half the cost;
#  - the FM's tone goes through a 10 Hz DC blocker ahead of the note's gain
#    (beta 12): its 1:1 stack carries DC, which thumped as notes started and
#    stopped. (Overcast's own FM still has it.)
import re

src = open('poly4/dsp/engines.h').read()
dst = open('rain/dsp/lane_engines.h').read()
start = src.index('// Band-limited sawtooth')
end = src.index('}  // namespace poly4')
body = src[start:end].replace('kNumVoices', 'kLaneVoices').replace(
    'const VoiceRender& r', 'const LaneRender& r')


def sub(old, new, count):
  global body
  n = body.count(old)
  assert n == count, (old, n)
  body = body.replace(old, new)


sub('    ensemble_.Process(mono, out, r.character, size);\n',
    '    post_amount_ = r.character;\n', 2)                       # Strings
sub('    rotary_.Process(mono, out, out, r.character, size);\n',
    '    post_amount_ = r.character;\n', 1)                       # Organ
sub('    ensemble_.Process(mono, out, 0.55f, size);\n',
    '    post_amount_ = 0.55f;\n', 1)                              # Choir
sub('    ensemble_.Process(mono, out, 0.3f, size);\n',
    '    post_amount_ = 0.3f;\n', 1)                               # FM
sub('      for (int c = 0; c < 2; ++c) {\n        float s = 0.12f * x[c];',
    '      for (int c = 0; c < 1; ++c) {\n        float s = 0.12f * x[c];', 1)
sub('        y[c] = s;\n      }\n',
    '        y[c] = s;\n      }\n      y[1] = y[0];\n', 1)

# FM: DC blocker, per voice.
sub('        s *= 0.5f * g[v];\n        g[v] += r.gain_increment[v];\n',
    '        float ac = s - dc_x_[v] + DcBlocker::coefficient() * dc_y_[v];\n'
    '        dc_x_[v] = s;\n        dc_y_[v] = ac;\n'
    '        s = 0.5f * g[v] * ac;\n        g[v] += r.gain_increment[v];\n', 1)
sub('      lfo_phase_[v] = stmlib::Random::GetFloat();\n',
    '      lfo_phase_[v] = stmlib::Random::GetFloat();\n'
    '      dc_x_[v] = dc_y_[v] = 0.0f;\n', 1)
sub('  float lfo_phase_[kLaneVoices];\n',
    '  float lfo_phase_[kLaneVoices];\n'
    '  float dc_x_[kLaneVoices];\n  float dc_y_[kLaneVoices];\n', 1)

ENSEMBLE_POST = '''  // Rain: the ensemble runs after the lane's filter.
  void PostProcess(const float* mono, StereoFrame* out, size_t size) {
    ensemble_.Process(mono, out, post_amount_, size);
  }

 private:
  float post_amount_;
'''
ROTARY_POST = '''  // Rain: the rotary speaker runs after the lane's filter.
  void PostProcess(const float* mono, StereoFrame* out, size_t size) {
    rotary_.Process(mono, out, out, post_amount_, size);
  }

 private:
  float post_amount_;
'''
parts = re.split(r'(\nclass \w+Engine \{)', body)
out = parts[0]
for i in range(1, len(parts), 2):
  header, cls = parts[i], parts[i + 1]
  post = ROTARY_POST if 'Organ' in header else ENSEMBLE_POST
  assert cls.count('\n private:\n') == 1, header
  cls = cls.replace('\n private:\n', '\n' + post, 1)
  out += header + cls
body = out

d_start = dst.index('// Band-limited sawtooth')
d_end = dst.index('}  // namespace lane')
open('rain/dsp/lane_engines.h', 'w').write(dst[:d_start] + body + dst[d_end:])
print('rain/dsp/lane_engines.h updated')
