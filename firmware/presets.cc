// Rain — the eight factory presets (MIT License).
//
// Each one shows another side of the module: its own scale, tempo, loop
// behaviour, sounds and registers, and its own routing through the effects
// (some lanes go into an effect, others stay out of it). All are in C at
// PITCH noon; the key follows PITCH and V/OCT as always.

#include "rain/presets.h"

#include <cmath>

namespace rain {

namespace {

struct LaneDef {
  int sound;
  int voice;          // DX7 voice (0-based, TEXTURE), or -1: timbre below
  float timbre;
  float character;
  float density;
  float range;
  float cutoff;
  int rate;           // 0 /16, 1 /8, 2 /6, 3 /4, 4 /3, 5 /2, 6 x1, 7 x3/2,
                      // 8 x2, 9 x3, 10 x4, 11 x6
  int register_;      // 0 C2, 1 C3, 2 C4, 3 C5, 4 C6 (PITCH noon)
  float attack;       // seconds
  float release;      // seconds
};

struct PresetDef {
  const char* name;
  uint32_t seed;
  LaneDef lane[kNumLanes];
  // Generator.
  int scale;          // 0 major, 1 dorian, 2 phrygian, 3 lydian, 4 mixolydian,
                      // 5 minor, 6 harmonic minor, 7 major pent., 8 minor
                      // pent., 9 hijaz, 10 in-sen, 11 whole tone
  float lock;         // < 0.45 new notes come in, 0.45..0.55 locked, > shuffled
  int notes;          // notes kept by STEPS (scale size = all)
  int length;         // 0..11: 1 2 3 4 5 6 7 8 10 12 14 16 steps
  float jitter;
  float bpm;
  float dynamics;
  float gate;
  float scatter;
  float filter_env;
  // Delay.
  int delay_note;     // 0..11: 1/4 1/3 1/2 2/3 3/4 1 4/3 3/2 2 3 4 6 ticks
  float feedback;     // 0.1 per repeat up to 0.4, 0.5 = 6, 0.6 = 11, 0.7 = inf
  float delay_tone;
  float wow;
  float echo_level;
  // Chorus.
  float chorus_rate;
  float chorus_depth;
  float chorus_tone;
  int chorus_mode;    // 0 I, 1 II, 2 I + II, 3 ensemble
  float chorus_level;
  // Reverb.
  float predelay_ms;
  float decay_s;
  float reverb_tone;
  float reverb_mod;
  float reverb_level;
  // Master.
  float volume;
  float width;
  float dj_filter;
  float tape;
  float global_mix;
  // Sends: lanes 1-4, then the audio input.
  float delay_send[kNumLanes + 1];
  float chorus_send[kNumLanes + 1];
  float reverb_send[kNumLanes + 1];
  bool reverse;
};

const PresetDef kPresets[kNumPresets] = {
  // 1. Rain: the first factory sound. An electric piano and a vibraphone
  // over a slow string bass and a sparse choir, C dorian, through a long
  // plate; the dotted delay only on the keys.
  { "Rain", 0x9e3779b9u, {
      { SOUND_DX_EP, 22, 0.0f, 0.5f, 0.42f, 0.5f, 0.8f, 6, 1, 0.002f, 1.6f },
      { SOUND_DX_KEYS_PERC, 18, 0.0f, 0.45f, 0.22f, 0.55f, 0.85f, 8, 2, 0.001f, 2.6f },
      { SOUND_STRINGS, -1, 0.35f, 0.6f, 0.62f, 0.2f, 0.5f, 3, 0, 0.4f, 3.0f },
      { SOUND_CHOIR, -1, 0.3f, 0.35f, 0.5f, 0.35f, 0.75f, 1, 1, 1.5f, 5.0f } },
    1, 0.3f, 6, 7, 0.15f, 73.485f, 0.45f, 0.5f, 0.4f, 0.15f,
    7, 0.45f, 0.45f, 0.1f, 0.28f,
    0.35f, 0.5f, 0.5f, 0, 0.15f,
    24.85f, 7.613f, 0.45f, 0.5f, 0.56f,
    0.5f, 0.5f, 0.5f, 0.0f, 1.0f,
    { 1.0f, 1.0f, 0.0f, 0.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    false },
  // 2. Kyoto: in-sen. A koto line with a soft FM flute above it, a temple
  // bell and a low string drone; the phrase comes back with small changes.
  { "Kyoto", 0x227e7d4fu, {
      { SOUND_DX_KEYS_PERC, 13, 0.0f, 0.7f, 0.5f, 0.55f, 1.0f, 6, 2, 0.001f, 2.5f },
      { SOUND_FM, -1, 0.0f, 0.2f, 0.3f, 0.5f, 0.55f, 5, 3, 0.08f, 1.8f },
      { SOUND_STRINGS, -1, 0.15f, 0.3f, 0.6f, 0.15f, 0.45f, 1, 0, 1.2f, 4.0f },
      { SOUND_DX_KEYS_PERC, 20, 0.0f, 0.45f, 0.35f, 0.4f, 0.55f, 2, 2, 0.001f, 5.0f } },
    10, 0.4f, 5, 6, 0.3f, 66.0f, 0.55f, 0.6f, 0.35f, 0.2f,
    5, 0.35f, 0.4f, 0.35f, 0.3f,
    0.3f, 0.4f, 0.5f, 0, 0.2f,
    55.0f, 6.0f, 0.4f, 0.5f, 0.6f,
    0.500f, 0.55f, 0.5f, 0.15f, 1.0f,
    { 1.0f, 0.5f, 0.0f, 0.6f, 1.0f },
    { 0.0f, 1.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 0.6f, 1.0f, 1.0f },
    false },
  // 3. Glass Cathedral: lydian, very slow. An ice pad, glassy FM bells in
  // the delay, a string bass and a far choir, in an 18 s plate; mostly new
  // notes, so it keeps changing.
  { "Glass Cathedral", 0xa8389d89u, {
      { SOUND_DX_ORGAN_PADS, 10, 0.0f, 0.5f, 0.55f, 0.45f, 0.75f, 3, 2, 1.5f, 6.0f },
      { SOUND_FM, -1, 1.0f, 0.35f, 0.3f, 0.7f, 0.9f, 6, 3, 0.001f, 3.0f },
      { SOUND_STRINGS, -1, 0.3f, 0.6f, 0.7f, 0.2f, 0.45f, 1, 0, 2.0f, 6.0f },
      { SOUND_CHOIR, -1, 0.25f, 0.7f, 0.4f, 0.35f, 0.7f, 2, 2, 2.5f, 7.0f } },
    3, 0.15f, 6, 7, 0.25f, 50.0f, 0.4f, 0.85f, 0.6f, 0.3f,
    6, 0.58f, 0.35f, 0.15f, 0.35f,
    0.25f, 0.6f, 0.55f, 3, 0.35f,
    90.0f, 18.0f, 0.55f, 0.75f, 0.75f,
    0.327f, 0.62f, 0.5f, 0.0f, 1.0f,
    { 0.0f, 1.0f, 0.0f, 0.0f, 0.5f },
    { 1.0f, 0.0f, 1.0f, 0.5f, 0.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    false },
  // 4. Berlin: a locked sequence, minor. A squelchy bass and a fast analog
  // arpeggio over a 6-step loop (it drifts against the bar), a detuned saw
  // pad and FM bell accents; dotted echoes on the arpeggio only.
  { "Berlin", 0x97056e16u, {
      { SOUND_DX_BASS, 1, 0.0f, 0.85f, 0.85f, 0.35f, 0.75f, 8, 0, 0.001f, 0.5f },
      { SOUND_DX_BASS, 14, 0.0f, 0.4f, 0.42f, 0.7f, 0.35f, 10, 2, 0.001f, 0.35f },
      { SOUND_STRINGS, -1, 0.85f, 0.7f, 0.6f, 0.3f, 0.45f, 3, 1, 0.8f, 2.5f },
      { SOUND_FM, -1, 0.75f, 0.45f, 0.18f, 0.5f, 0.8f, 6, 3, 0.001f, 1.5f } },
    5, 0.5f, 5, 5, 0.0f, 118.0f, 0.25f, 0.45f, 0.3f, 0.65f,
    4, 0.42f, 0.45f, 0.05f, 0.35f,
    0.45f, 0.5f, 0.5f, 1, 0.3f,
    25.0f, 2.5f, 0.5f, 0.4f, 0.4f,
    0.342f, 0.6f, 0.5f, 0.25f, 1.0f,
    { 0.0f, 1.0f, 0.3f, 1.0f, 1.0f },
    { 0.0f, 0.5f, 1.0f, 0.0f, 0.0f },
    { 0.0f, 0.6f, 1.0f, 1.0f, 1.0f },
    false },
  // 5. Desert: hijaz. A sitar in fast flurries and a reedy FM line through
  // a warbling tape echo, over a chest-voice choir and a cello; no chorus,
  // a dark plate and warm tape.
  { "Desert", 0x6f07f544u, {
      { SOUND_DX_KEYS_PERC, 12, 0.0f, 0.4f, 0.45f, 0.5f, 0.58f, 8, 2, 0.001f, 1.5f },
      { SOUND_CHOIR, -1, 0.5f, 0.2f, 0.5f, 0.25f, 0.7f, 3, 1, 1.2f, 4.0f },
      { SOUND_DX_ORCHESTRA, 0, 0.0f, 0.5f, 0.6f, 0.25f, 0.65f, 5, 0, 0.15f, 1.5f },
      { SOUND_FM, -1, 0.5f, 0.35f, 0.25f, 0.6f, 0.75f, 6, 2, 0.12f, 1.2f } },
    9, 0.25f, 7, 9, 0.35f, 84.0f, 0.6f, 0.55f, 0.4f, 0.25f,
    3, 0.5f, 0.35f, 0.55f, 0.35f,
    0.3f, 0.4f, 0.5f, 0, 0.0f,
    45.0f, 5.0f, 0.3f, 0.3f, 0.5f,
    0.411f, 0.55f, 0.45f, 0.35f, 1.0f,
    { 1.0f, 0.0f, 0.0f, 1.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 0.5f, 1.0f, 1.0f },
    false },
  // 6. Reverse Dreams: whole tone, the delay reversed. A soft electric
  // piano and a glockenspiel (3 against 2) fall backwards into a wide,
  // airy plate over an ethereal pad; the loop is shuffled, so the same
  // notes come back in new orders.
  { "Reverse Dreams", 0x6cc05e28u, {
      { SOUND_DX_EP, 23, 0.0f, 0.45f, 0.55f, 0.6f, 0.62f, 6, 2, 0.002f, 2.5f },
      { SOUND_DX_ORGAN_PADS, 19, 0.0f, 0.5f, 0.5f, 0.4f, 0.7f, 3, 1, 1.0f, 5.0f },
      { SOUND_DX_KEYS_PERC, 19, 0.0f, 0.4f, 0.35f, 0.6f, 0.7f, 7, 3, 0.001f, 2.0f },
      { SOUND_STRINGS, -1, 0.2f, 0.5f, 0.55f, 0.1f, 0.45f, 1, 0, 1.5f, 5.0f } },
    11, 0.75f, 6, 9, 0.2f, 60.0f, 0.45f, 0.7f, 0.8f, 0.1f,
    7, 0.55f, 0.5f, 0.25f, 0.45f,
    0.5f, 0.35f, 0.6f, 2, 0.3f,
    70.0f, 10.0f, 0.7f, 0.65f, 0.6f,
    0.330f, 0.65f, 0.5f, 0.05f, 1.0f,
    { 1.0f, 0.4f, 1.0f, 0.0f, 1.0f },
    { 1.0f, 1.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    true },
  // 7. Chamber: harmonic minor, a string quartet with horns. Cello, violas,
  // violins (VIOLINS 2) and French horns, legato, in a long 16-step phrase; no delay,
  // no chorus, only a hall-sized plate.
  { "Chamber", 0xa38f77aeu, {
      { SOUND_DX_ORCHESTRA, 0, 0.0f, 0.5f, 0.75f, 0.3f, 0.7f, 5, 0, 0.08f, 1.2f },
      { SOUND_DX_ORCHESTRA, 5, 0.0f, 0.5f, 0.55f, 0.4f, 0.85f, 6, 1, 0.06f, 1.0f },
      { SOUND_DX_ORCHESTRA, 15, 0.0f, 0.4f, 0.6f, 0.6f, 0.6f, 6, 2, 0.05f, 1.0f },
      { SOUND_DX_ORCHESTRA, 18, 0.0f, 0.5f, 0.4f, 0.3f, 0.7f, 3, 1, 0.25f, 2.0f } },
    6, 0.35f, 5, 11, 0.12f, 92.0f, 0.5f, 0.9f, 0.25f, 0.15f,
    5, 0.3f, 0.5f, 0.0f, 0.0f,
    0.3f, 0.4f, 0.5f, 0, 0.0f,
    35.0f, 3.0f, 0.45f, 0.35f, 0.5f,
    0.354f, 0.6f, 0.5f, 0.0f, 1.0f,
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    false },
  // 8. Lo-fi Sunday: mixolydian, a one-bar loop played loose. A Wurlitzer-
  // style piano, a rotary organ, an electric bass and an "oo" choir, through
  // a wobbly echo, warm tape and the DJ filter's low-pass.
  { "Lo-fi Sunday", 0x7c99e198u, {
      { SOUND_DX_EP, 2, 0.0f, 0.45f, 0.5f, 0.5f, 0.6f, 6, 2, 0.002f, 1.6f },
      { SOUND_ORGAN, -1, 0.6f, 0.5f, 0.45f, 0.3f, 0.55f, 3, 1, 0.03f, 0.8f },
      { SOUND_DX_BASS, 7, 0.0f, 0.88f, 0.55f, 0.3f, 0.8f, 6, 0, 0.001f, 0.6f },
      { SOUND_CHOIR, -1, 0.0f, 0.5f, 0.35f, 0.3f, 0.45f, 1, 1, 1.0f, 3.0f } },
    4, 0.42f, 5, 7, 0.55f, 82.0f, 0.5f, 0.6f, 0.3f, 0.1f,
    7, 0.3f, 0.3f, 0.7f, 0.3f,
    0.3f, 0.5f, 0.45f, 0, 0.25f,
    20.0f, 1.6f, 0.35f, 0.3f, 0.35f,
    0.406f, 0.45f, 0.36f, 0.6f, 1.0f,
    { 1.0f, 0.3f, 0.0f, 0.5f, 1.0f },
    { 1.0f, 0.0f, 0.0f, 1.0f, 0.0f },
    { 1.0f, 1.0f, 0.2f, 1.0f, 1.0f },
    false },
};

const int kScaleSize[kNumScales] = { 7, 7, 7, 7, 7, 7, 7, 5, 5, 7, 5, 6 };

inline float Clamp01(float x) {
  return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x);
}

}  // namespace

float TempoValue(float bpm) {
  return Clamp01(logf(bpm / 30.0f) / logf(6.0f));
}

float DecayValue(float seconds) {
  return Clamp01(logf(seconds / 0.8f) / logf(25.0f));
}

float PredelayValue(float ms) {
  // The reverb's pre-delay is 120 ms x knob^1.5.
  return Clamp01(powf(ms / 120.0f, 2.0f / 3.0f));
}

float StepsValue(int notes, int size) {
  // ActiveNotes(): keep = 1 - (steps - 0.2) / 0.7, notes = 1 + round(keep
  // (size - 1)). The middle of the range that gives `notes`.
  if (notes >= size) return 0.15f;
  float keep = static_cast<float>(notes - 1) / static_cast<float>(size - 1);
  float steps = 0.2f + 0.7f * (1.0f - keep);
  return Clamp01(steps);
}

const char* PresetName(int n) {
  return kPresets[n & 7].name;
}

uint32_t PresetSeed(int n) {
  return kPresets[n & 7].seed;
}

void FactoryPreset(int n, State* s) {
  const PresetDef& p = kPresets[n & 7];
  for (int l = 0; l < kNumLanes; ++l) {
    const LaneDef& d = p.lane[l];
    float* v = s->lane[l];
    v[LANE_DENSITY] = d.density;
    v[LANE_RANGE] = d.range;
    v[LANE_CUTOFF] = d.cutoff;
    v[LANE_TIMBRE] = d.voice >= 0 ? StepValue(d.voice, 32) : d.timbre;
    v[LANE_CHARACTER] = d.character;
    v[LANE_RATE] = StepValue(d.rate, kNumRates);
    v[LANE_REGISTER] = StepValue(d.register_, kNumRegisters);
    v[LANE_ATTACK] = AttackValue(d.attack);
    v[LANE_RELEASE] = ReleaseValue(d.release);
    v[LANE_SOUND] = StepValue(d.sound, SOUND_LAST);
  }
  float* g = s->global;
  g[G_SCALE] = StepValue(p.scale, kNumScales);
  g[G_LOCK] = p.lock;
  g[G_STEPS] = StepsValue(p.notes, kScaleSize[p.scale]);
  g[G_LENGTH] = StepValue(p.length, kNumLengths);
  g[G_JITTER] = p.jitter;
  g[G_TEMPO] = TempoValue(p.bpm);
  g[G_DYNAMICS] = p.dynamics;
  g[G_GATE] = p.gate;
  g[G_SCATTER] = p.scatter;
  g[G_FILTER_ENV] = p.filter_env;
  g[G_DELAY_TIME] = StepValue(p.delay_note, kNumDelayNotes);
  g[G_DELAY_FEEDBACK] = p.feedback;
  g[G_DELAY_TONE] = p.delay_tone;
  g[G_DELAY_WOW] = p.wow;
  g[G_DELAY_MIX] = p.echo_level;
  g[G_CHORUS_RATE] = p.chorus_rate;
  g[G_CHORUS_DEPTH] = p.chorus_depth;
  g[G_CHORUS_TONE] = p.chorus_tone;
  g[G_CHORUS_MODE] = StepValue(p.chorus_mode, 4);
  g[G_CHORUS_MIX] = p.chorus_level;
  g[G_REVERB_PREDELAY] = PredelayValue(p.predelay_ms);
  g[G_REVERB_DECAY] = DecayValue(p.decay_s);
  g[G_REVERB_TONE] = p.reverb_tone;
  g[G_REVERB_MOD] = p.reverb_mod;
  g[G_REVERB_MIX] = p.reverb_level;
  g[G_VOLUME] = p.volume;
  g[G_WIDTH] = p.width;
  g[G_MASTER_FILTER] = p.dj_filter;
  g[G_TAPE] = p.tape;
  g[G_GLOBAL_MIX] = p.global_mix;
  for (int i = 0; i <= kNumLanes; ++i) {
    g[G_DELAY_SEND_1 + i] = p.delay_send[i];
    g[G_CHORUS_SEND_1 + i] = p.chorus_send[i];
    g[G_REVERB_SEND_1 + i] = p.reverb_send[i];
  }
  s->reverse = p.reverse;
}

}  // namespace rain
