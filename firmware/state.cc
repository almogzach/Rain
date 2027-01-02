// Rain — panel state, factory sound and the saved record (MIT License).

#include "rain/state.h"

#include <cmath>
#include <cstring>

#include "rain/dsp/lane.h"
#include "rain/presets.h"

namespace rain {

static inline float LogRatio(float x, float min, float max) {
  float v = logf(x / min) / logf(max / min);
  return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

float AttackValue(float seconds) { return LogRatio(seconds, 0.001f, 8.0f); }

float ReleaseValue(float seconds) {
  int i = 0;
  while (i < kNumReleasePoints - 2 && seconds > kReleaseCurve[i + 1].seconds) ++i;
  const ReleasePoint& a = kReleaseCurve[i];
  const ReleasePoint& b = kReleaseCurve[i + 1];
  return a.knob + (b.knob - a.knob) * LogRatio(seconds, a.seconds, b.seconds);
}

float ReleaseFromBeta13(float knob) {
  return ReleaseValue(kReleaseMin * expf(knob * logf(kReleaseMax / kReleaseMin)));
}

void DefaultState(State* s) {
  FactoryPreset(0, s);
  s->lane_index = 0;
  s->fx_page = 0;
  s->screen = SCREEN_LANES;
  s->load_held = false;
  s->octave_lock = false;
  s->hold = false;
  s->freeze = false;
  s->preset = 0;
  s->freeze_held = false;
}

void CopySound(const State& from, State* to) {
  memcpy(to->lane, from.lane, sizeof(to->lane));
  memcpy(to->global, from.global, sizeof(to->global));
  to->reverse = from.reverse;
}

float InsertMixToReturn(float mix) {
  if (mix >= 0.5f) return 1.0f;
  if (mix <= 0.0f) return 0.0f;
  const float kHalfPi = 1.57079632679f;
  return asinf(tanf(mix * kHalfPi)) / kHalfPi;
}

static inline uint8_t ToByte(float v) {
  if (v < 0.0f) v = 0.0f;
  if (v > 1.0f) v = 1.0f;
  return static_cast<uint8_t>(v * 255.0f + 0.5f);
}

static inline uint8_t VolumeToByte(float v) {
  if (v < 0.0f) v = 0.0f;
  if (v > 1.0f) v = 1.0f;
  return static_cast<uint8_t>(1.5f + v * 254.0f);
}

static inline float ByteToVolume(uint8_t b) {
  return b == 0 ? kLaneVolumeNoon : static_cast<float>(b - 1) / 254.0f;
}

void PackRecord(const State& s, Record* r) {
  memset(r, 0, sizeof(*r));
  r->magic = kRecordMagic;
  r->version = kRecordVersion;
  r->lane_index = static_cast<uint8_t>(s.lane_index & 3);
  r->fx_page = static_cast<uint8_t>(s.fx_page & 3);
  r->screen = static_cast<uint8_t>(s.screen);
  r->release_curve = kRecordReleaseCurve;
  r->outputs = OutputsSplit(s.global[G_OUTPUTS]) ? 1 : 0;
  r->flags = (s.octave_lock ? 1 : 0) | (s.hold ? 2 : 0) | (s.reverse ? 4 : 0);
  for (int l = 0; l < kNumLanes; ++l) {
    for (int p = 0; p < LANE_PARAM_LAST; ++p) {
      r->lane[l][p] = ToByte(s.lane[l][p]);
    }
    r->lane[l][kRecordVolume] = VolumeToByte(s.global[G_LANE_VOLUME_1 + l]);
    r->lane[l][kRecordSounds] = SOUND_LAST;
  }
  for (int g = 0; g < kNumSavedGlobals; ++g) {
    r->global[g] = ToByte(s.global[g]);
  }
  r->global[kRecordScales] = kNumScales;
}

bool UnpackRecord(const Record& r, State* s) {
  if (r.magic != kRecordMagic || r.version < 1 ||
      r.version > kRecordVersion || r.screen > SCREEN_FX) {
    return false;
  }
  s->lane_index = r.lane_index & 3;
  s->fx_page = r.fx_page & 3;
  s->screen = r.screen;
  s->octave_lock = (r.flags & 1) != 0;
  s->hold = (r.flags & 2) != 0;
  s->reverse = (r.flags & 4) != 0;
  s->global[G_OUTPUTS] = r.outputs == 1 ? 1.0f : 0.0f;
  s->load_held = false;
  s->freeze = false;
  s->freeze_held = false;
  for (int l = 0; l < kNumLanes; ++l) {
    for (int p = 0; p < LANE_PARAM_LAST; ++p) {
      s->lane[l][p] = static_cast<float>(r.lane[l][p]) / 255.0f;
    }
    if (r.release_curve == 0) {
      s->lane[l][LANE_RELEASE] = ReleaseFromBeta13(s->lane[l][LANE_RELEASE]);
    }
    s->global[G_LANE_VOLUME_1 + l] = ByteToVolume(r.lane[l][kRecordVolume]);
    // Saved with another number of sounds: the same sound's new position.
    const int sounds = r.lane[l][kRecordSounds] ? r.lane[l][kRecordSounds] : 12;
    if (sounds != SOUND_LAST) {
      int sound = static_cast<int>(s->lane[l][LANE_SOUND] * sounds);
      CONSTRAIN(sound, 0, sounds - 1);
      CONSTRAIN(sound, 0, SOUND_LAST - 1);
      s->lane[l][LANE_SOUND] = StepValue(sound, SOUND_LAST);
    }
  }
  for (int g = 0; g < kNumSavedGlobals; ++g) {
    s->global[g] = static_cast<float>(r.global[g]) / 255.0f;
  }
  // Saved with another number of scales: the same scale's new position.
  const int scales = r.global[kRecordScales] ? r.global[kRecordScales] : 12;
  if (scales != kNumScales) {
    int scale = static_cast<int>(s->global[G_SCALE] * scales);
    CONSTRAIN(scale, 0, scales - 1);
    CONSTRAIN(scale, 0, kNumScales - 1);
    s->global[G_SCALE] = StepValue(scale, kNumScales);
  }
  State defaults;
  DefaultState(&defaults);
  if (r.version == 1) {
    // Beta 1 saves had no delay sends: the factory ones.
    for (int g = G_DELAY_SEND_1; g <= G_DELAY_SEND_INPUT; ++g) {
      s->global[g] = defaults.global[g];
    }
  }
  if (r.version <= 2) {
    // Betas 1-2: chorus and reverb took every lane, as inserts with an
    // equal-power dry/wet. As sends (dry untouched) the same balance of wet
    // to dry needs sin(m' pi/2) = tan(m pi/2).
    for (int g = G_CHORUS_SEND_1; g <= G_REVERB_SEND_INPUT; ++g) {
      s->global[g] = 1.0f;
    }
    s->global[G_CHORUS_MIX] = InsertMixToReturn(s->global[G_CHORUS_MIX]);
    s->global[G_REVERB_MIX] = InsertMixToReturn(s->global[G_REVERB_MIX]);
  }
  return true;
}

void InitBank(Bank* b) {
  memset(b, 0, sizeof(*b));
  b->magic = kBankMagic;
  b->version = kBankVersion;
}

bool BankValid(const Bank& b) {
  return b.magic == kBankMagic && b.version == kBankVersion &&
      b.active < kNumSlots;
}

}  // namespace rain
