// Rain — panel state, factory sound and the saved record (MIT License).
//
// The saved record lives in flash sector 11, like Overcast's, with its own
// magic byte: each firmware ignores the other's record (and erases it on its
// first save), so switching firmware never loads foreign values.

#ifndef RAIN_STATE_H_
#define RAIN_STATE_H_

#include "stmlib/stmlib.h"

#include "rain/rain_params.h"

namespace rain {

struct State {
  float lane[kNumLanes][LANE_PARAM_LAST];  // 0..1
  float global[G_LAST];                    // 0..1
  int lane_index;     // orange LED: the lane on the knobs
  int fx_page;        // green LED: effect page
  int screen;         // Screen
  bool load_held;     // transient: LOAD layer
  bool octave_lock;   // PITCH in octaves
  bool hold;          // FREEZE button: the loop is held (locked)
  bool reverse;       // reverse delay
  bool freeze;        // FREEZE jack: delay + reverb hold (not saved)
  int preset;         // the preset slot (0..7) this sound was loaded from
  bool freeze_held;   // transient: FREEZE button down (POSITION browses)
};

inline float* ParamPtr(State* s, int param) {
  return IsLaneParam(param) ? &s->lane[s->lane_index & 3][param]
                            : &s->global[param - kGlobalBase];
}

inline float ParamValue(const State& s, int param) {
  return IsLaneParam(param) ? s.lane[s.lane_index & 3][param]
                            : s.global[param - kGlobalBase];
}

// Middle of step i of n.
inline float StepValue(int i, int n) {
  return (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
}

// Knob value for an attack (1 ms .. 8 s) or release (30 ms .. 12 s) time.
float AttackValue(float seconds);
float ReleaseValue(float seconds);
// A RELEASE position from up to beta 13 (one exponential) as the position
// that gives the same time now.
float ReleaseFromBeta13(float knob);

// The panel at power-on with factory preset 1.
void DefaultState(State* s);
// Copies the sound (lanes, globals, reverse) but not the panel position.
void CopySound(const State& from, State* to);

// An old (beta 1-2) insert dry/wet as a send's return level with the same
// wet-to-dry balance.
float InsertMixToReturn(float mix);

const uint8_t kRecordMagic = 0xd5;   // Overcast's is 0xb7
const uint8_t kRecordVersion = 3;   // 2: delay sends; 3: chorus and reverb sends

// The lane volumes (beta 11) use a spare byte of each lane, always 0 in older
// saves: 0 = never set, noon; 1..255 = 0..1 (128 is exactly noon). The version
// stays 3: older saves load as they were, and beta 10 still reads beta 11's
// (without the volumes).
const int kRecordVolume = 10;
// Lane byte 11: how many sounds the knob had when the lane was saved, since
// the sound is stored as a knob position. 0 (saves up to beta 12) = 12.
const int kRecordSounds = 11;
// Which curve RELEASE was saved on, a spare byte up to beta 13: 0 = the plain
// exponential, 1 = kReleaseCurve (dsp/lane.h). Raise it if the curve changes.
const uint8_t kRecordReleaseCurve = 1;
// Global byte 47: how many steps SCALE had when saved (it is stored as a knob
// position). 0 (saves up to beta 19) = 12.
const int kRecordScales = 47;
const int kNumSavedGlobals = G_LANE_VOLUME_1;  // the rest is in global[]

struct Record {
  uint8_t magic;
  uint8_t version;
  uint8_t lane_index;
  uint8_t fx_page;
  uint8_t screen;
  uint8_t flags;              // bit 0: octave lock, 1: hold, 2: reverse
  uint8_t release_curve;      // kRecordReleaseCurve
  uint8_t outputs;            // beta 18: 1 = split; 0 (older saves) = stereo
  uint8_t lane[kNumLanes][12];  // 10 parameters, [kRecordVolume], [kRecordSounds]
  uint8_t global[48];         // versions 1-2: 40 bytes, then 8 zero bytes
};
static_assert(sizeof(Record) == 104, "record size");
static_assert(LANE_PARAM_LAST <= kRecordVolume, "lane record too small");
static_assert(G_LAST == G_LANE_VOLUME_1 + kNumLanes + 1 && G_LAST == G_OUTPUTS + 1,
              "volumes, then outputs, come last");
static_assert(kNumSavedGlobals <= kRecordScales, "global record too small");

void PackRecord(const State& s, Record* r);
// False if the record is not ours (Overcast's, older, garbage).
bool UnpackRecord(const Record& r, State* s);

// The eight preset slots, saved as one block (beta 4). A slot whose bit in
// `user` is clear plays its factory preset (presets.cc); `active` is the
// slot loaded at power-on (the last one saved into). Beta 1-3 saves (a
// single Record) are not read: the slots start as the factory presets.
const uint8_t kBankMagic = 0xd6;
const uint8_t kBankVersion = 1;
const int kNumSlots = 8;

struct Bank {
  uint8_t magic;
  uint8_t version;
  uint8_t active;
  uint8_t user;               // bit n: slot n holds a user save
  uint8_t reserved[4];
  Record slot[kNumSlots];
};
static_assert(sizeof(Bank) == 840, "bank size");
static_assert(sizeof(Bank) % 4 == 0, "flash writes whole words");

void InitBank(Bank* b);
bool BankValid(const Bank& b);

}  // namespace rain

#endif  // RAIN_STATE_H_
