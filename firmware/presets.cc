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
  { "Glass Cathedral", 0x9e3779b9u, {
      { SOUND_DX_EP, 22, 0.0f, 0.45f, 0.48f, 0.45f, 0.72f, 6, 1, 0.002f, 1.6f },
      { SOUND_DX_KEYS_PERC, 18, 0.0f, 0.45f, 0.3f, 0.55f, 0.85f, 8, 2, 0.001f, 2.6f },
      { SOUND_CHOIR, -1, 0.22f, 0.25f, 0.65f, 0.15f, 0.52f, 3, 0, 1.4f, 4.8f },
      { SOUND_FM, -1, 0.95f, 0.35f, 0.26f, 0.55f, 0.88f, 6, 3, 0.004f, 3.2f } },
    3, 0.3f, 6, 11, 0.18f, 68.0f, 0.45f, 0.65f, 0.5f, 0.2f,
    7, 0.5f, 0.42f, 0.12f, 0.34f,
    0.3f, 0.48f, 0.52f, 3, 0.25f,
    60.0f, 12.0f, 0.5f, 0.6f, 0.5f,
    0.446f, 0.6f, 0.5f, 0.0f, 1.0f,
    { 1.0f, 1.0f, 0.0f, 0.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 0.85f, 1.0f, 0.65f, 1.0f, 1.0f },
    false },
  { "Tresor 3AM", 0x97056e16u, {
      { SOUND_DX_BASS, 1, 0.0f, 0.55f, 0.72f, 0.4f, 0.62f, 6, 1, 0.001f, 1.4f },
      { SOUND_DX_BASS, 14, 0.0f, 0.44f, 0.48f, 0.68f, 0.48f, 8, 1, 0.001f, 1.4f },
      { SOUND_STRINGS, -1, 0.72f, 0.58f, 0.62f, 0.45f, 0.48f, 3, 2, 0.9f, 4.5f },
      { SOUND_FM, -1, 0.82f, 0.4f, 0.32f, 0.65f, 0.84f, 5, 3, 0.001f, 3.5f } },
    2, 0.32f, 6, 9, 0.04f, 124.0f, 0.34f, 0.85f, 0.36f, 0.45f,
    4, 0.46f, 0.44f, 0.05f, 0.36f,
    0.38f, 0.45f, 0.5f, 1, 0.24f,
    26.0f, 3.8f, 0.44f, 0.38f, 0.48f,
    0.345f, 0.58f, 0.5f, 0.0f, 1.0f,
    { 0.0f, 1.0f, 0.0f, 0.85f, 1.0f },
    { 0.0f, 0.35f, 0.9f, 0.0f, 0.0f },
    { 0.0f, 0.55f, 0.95f, 1.0f, 1.0f },
    false },
  { "Midnight Bhairav", 0x6f07f544u, {
      { SOUND_STRINGS, -1, 0.22f, 0.35f, 0.85f, 0.15f, 0.48f, 1, 0, 1.6f, 5.5f },
      { SOUND_DX_ORCHESTRA, 0, 0.0f, 0.48f, 0.56f, 0.52f, 0.66f, 4, 1, 0.14f, 2.0f },
      { SOUND_DX_KEYS_PERC, 12, 0.0f, 0.44f, 0.52f, 0.68f, 0.7f, 6, 2, 0.001f, 1.9f },
      { SOUND_FM, -1, 0.15f, 0.28f, 0.4f, 0.65f, 0.72f, 5, 3, 0.09f, 2.2f } },
    11, 0.28f, 7, 11, 0.22f, 82.0f, 0.55f, 0.62f, 0.42f, 0.2f,
    5, 0.44f, 0.42f, 0.24f, 0.34f,
    0.3f, 0.4f, 0.5f, 0, 0.14f,
    48.0f, 7.2f, 0.42f, 0.42f, 0.6f,
    0.4f, 0.58f, 0.5f, 0.0f, 1.0f,
    { 0.0f, 0.0f, 0.6f, 1.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 0.5f, 0.0f },
    { 0.5f, 0.72f, 0.85f, 1.0f, 1.0f },
    false },
  { "Kyoto Rain", 0x227e7d4fu, {
      { SOUND_DX_ORCHESTRA, 2, 0.0f, 0.45f, 0.6f, 0.18f, 0.52f, 2, 0, 0.55f, 5.0f },
      { SOUND_DX_KEYS_PERC, 13, 0.0f, 0.55f, 0.5f, 0.5f, 0.88f, 6, 1, 0.001f, 4.0f },
      { SOUND_DX_KEYS_PERC, 20, 0.0f, 0.45f, 0.3f, 0.45f, 0.68f, 4, 2, 0.001f, 8.0f },
      { SOUND_DX_ORGAN_PADS, 5, 0.0f, 0.4f, 0.38f, 0.4f, 0.65f, 5, 3, 0.18f, 5.0f } },
    10, 0.4f, 5, 8, 0.25f, 76.0f, 0.52f, 0.9f, 0.38f, 0.18f,
    5, 0.38f, 0.42f, 0.22f, 0.3f,
    0.28f, 0.4f, 0.5f, 0, 0.2f,
    52.0f, 6.2f, 0.44f, 0.45f, 0.58f,
    0.41f, 0.56f, 0.5f, 0.0f, 1.0f,
    { 0.0f, 0.9f, 0.45f, 0.4f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 0.85f, 0.0f },
    { 0.55f, 0.85f, 1.0f, 1.0f, 1.0f },
    false },
  { "Dorian Drift", 0xa8389d89u, {
      { SOUND_DX_BASS, 0, 0.0f, 0.45f, 0.68f, 0.4f, 0.64f, 4, 1, 0.001f, 0.65f },
      { SOUND_DX_EP, 23, 0.0f, 0.48f, 0.5f, 0.62f, 0.76f, 6, 1, 0.002f, 1.6f },
      { SOUND_DX_KEYS_PERC, 17, 0.0f, 0.5f, 0.46f, 0.7f, 0.85f, 7, 2, 0.001f, 1.4f },
      { SOUND_DX_KEYS_PERC, 19, 0.0f, 0.42f, 0.3f, 0.68f, 0.88f, 5, 3, 0.001f, 2.4f } },
    1, 0.34f, 7, 10, 0.14f, 102.0f, 0.48f, 0.56f, 0.46f, 0.2f,
    4, 0.45f, 0.48f, 0.1f, 0.34f,
    0.34f, 0.45f, 0.52f, 0, 0.2f,
    34.0f, 5.4f, 0.52f, 0.46f, 0.54f,
    0.43f, 0.6f, 0.5f, 0.0f, 1.0f,
    { 0.0f, 0.45f, 1.0f, 0.65f, 1.0f },
    { 0.0f, 0.7f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.55f, 0.75f, 1.0f, 1.0f },
    false },
  { "Kingston Dub", 0x6cc05e28u, {
      { SOUND_DX_BASS, 5, 0.0f, 0.52f, 0.7f, 0.42f, 0.66f, 5, 1, 0.001f, 0.75f },
      { SOUND_ORGAN, -1, 0.55f, 0.45f, 0.44f, 0.55f, 0.64f, 6, 1, 0.015f, 0.85f },
      { SOUND_DX_EP, 2, 0.0f, 0.45f, 0.42f, 0.68f, 0.74f, 7, 2, 0.002f, 1.6f },
      { SOUND_CHOIR, -1, 0.18f, 0.45f, 0.38f, 0.5f, 0.64f, 2, 3, 1.4f, 4.2f } },
    8, 0.68f, 5, 9, 0.2f, 74.0f, 0.46f, 0.58f, 0.38f, 0.18f,
    7, 0.56f, 0.38f, 0.32f, 0.42f,
    0.32f, 0.42f, 0.48f, 0, 0.16f,
    24.0f, 2.6f, 0.4f, 0.34f, 0.46f,
    0.4f, 0.54f, 0.5f, 0.0f, 1.0f,
    { 0.0f, 0.9f, 1.0f, 0.6f, 1.0f },
    { 0.0f, 0.0f, 0.45f, 0.6f, 0.0f },
    { 0.0f, 0.7f, 0.8f, 1.0f, 1.0f },
    false },
  { "Hyperion Arps", 0xa38f77aeu, {
      { SOUND_DX_BASS, 10, 0.0f, 0.48f, 0.76f, 0.45f, 0.6f, 6, 0, 0.001f, 1.3f },
      { SOUND_DX_ORGAN_PADS, 22, 0.0f, 0.48f, 0.55f, 0.5f, 0.66f, 3, 2, 1.2f, 6.5f },
      { SOUND_DX_KEYS_PERC, 14, 0.0f, 0.44f, 0.54f, 0.72f, 0.78f, 8, 2, 0.001f, 1.8f },
      { SOUND_DX_ORGAN_PADS, 19, 0.0f, 0.45f, 0.4f, 0.55f, 0.76f, 2, 3, 1.8f, 8.0f } },
    5, 0.36f, 7, 11, 0.06f, 110.0f, 0.38f, 0.85f, 0.46f, 0.32f,
    4, 0.48f, 0.46f, 0.08f, 0.36f,
    0.34f, 0.52f, 0.52f, 2, 0.28f,
    44.0f, 7.8f, 0.52f, 0.55f, 0.58f,
    0.32f, 0.62f, 0.5f, 0.0f, 1.0f,
    { 0.0f, 0.0f, 1.0f, 0.4f, 1.0f },
    { 0.0f, 0.9f, 0.25f, 0.7f, 0.0f },
    { 0.1f, 0.95f, 0.7f, 1.0f, 1.0f },
    false },
  { "Solar Chamber", 0x7c99e198u, {
      { SOUND_DX_ORCHESTRA, 1, 0.0f, 0.5f, 0.65f, 0.42f, 0.68f, 4, 0, 0.04f, 2.4f },
      { SOUND_DX_KEYS_PERC, 11, 0.0f, 0.5f, 0.52f, 0.65f, 0.82f, 6, 1, 0.001f, 3.5f },
      { SOUND_DX_KEYS_PERC, 17, 0.0f, 0.45f, 0.42f, 0.68f, 0.84f, 7, 2, 0.001f, 3.0f },
      { SOUND_DX_ORCHESTRA, 18, 0.0f, 0.48f, 0.44f, 0.52f, 0.74f, 3, 3, 0.35f, 4.5f } },
    4, 0.26f, 7, 11, 0.14f, 96.0f, 0.5f, 0.9f, 0.4f, 0.15f,
    4, 0.38f, 0.48f, 0.06f, 0.3f,
    0.3f, 0.4f, 0.5f, 0, 0.14f,
    36.0f, 4.6f, 0.48f, 0.4f, 0.52f,
    0.448f, 0.58f, 0.5f, 0.0f, 1.0f,
    { 0.0f, 0.45f, 0.85f, 0.0f, 0.8f },
    { 0.0f, 0.0f, 0.0f, 0.4f, 0.0f },
    { 0.2f, 0.75f, 0.65f, 1.0f, 1.0f },
    false },
};

const int kScaleSize[kNumScales] = { 7, 7, 7, 7, 7, 7, 7, 5, 5, 7, 5, 6,
                                     7, 7, 7, 7 };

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
  g[G_OUTPUTS] = 0.0f;  // stereo
  g[G_GLOBAL_MIX] = p.global_mix;
  for (int i = 0; i <= kNumLanes; ++i) {
    g[G_DELAY_SEND_1 + i] = p.delay_send[i];
    g[G_CHORUS_SEND_1 + i] = p.chorus_send[i];
    g[G_REVERB_SEND_1 + i] = p.reverb_send[i];
  }
  for (int l = 0; l < kNumLanes; ++l) {
    g[G_LANE_VOLUME_1 + l] = kLaneVolumeNoon;
  }
  s->reverse = p.reverse;
}

}  // namespace rain
