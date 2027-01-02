// Rain — moving harmony (MIT License). Beta 20, SCALE steps 13-16.
//
// Two triads at a time, a polychord: triad A, and triad B in close position
// above it, six notes in all. The chords are Zach's "Crooked Sun" ones, in
// Lydian on the root (the climax a tone up). They change every two bars, or
// every bar in MACHINE, where a 7-chord and an 11-chord sequence run side by
// side and only meet again after 77 bars. A bar is 8 ticks (8th notes).
//
// The lanes take parts (generator.cc): lane 1 the bass; of lanes 2-4 the
// fastest the arpeggio, the slowest the pad, the other one the lead.

#ifndef RAIN_HARMONY_H_
#define RAIN_HARMONY_H_

#include "stmlib/stmlib.h"

#include "rain/rain_params.h"

namespace rain {

enum Triad { TRIAD_C, TRIAD_EM, TRIAD_AM, TRIAD_G, TRIAD_BM, TRIAD_D };

enum Part { PART_BASS, PART_ARP, PART_LEAD, PART_PAD };

enum Progression {
  PROGRESSION_VERSE,
  PROGRESSION_CHORUS,
  PROGRESSION_SONG,     // 64 bars: verses, choruses, climax, coda
  PROGRESSION_MACHINE
};

const int kTicksPerBar = 8;
const int kLydian = 3;            // the scale of the passing notes
const int kChordNotes = 6;

struct Chord {
  int8_t note[kChordNotes];  // semitones from the root, rising: A, then B
  int8_t shift;              // the key, semitones up
  int32_t start;             // in ticks
  int32_t length;
};

inline bool IsProgression(int scale) { return scale >= kNumPlainScales; }

inline void BuildChord(int a, int b, int shift, Chord* c) {
  static const int8_t kTriads[6][3] = {
    { 0, 4, 7 }, { 4, 7, 11 }, { -3, 0, 4 },
    { -5, -1, 2 }, { -1, 2, 6 }, { 2, 6, 9 } };
  for (int i = 0; i < 3; ++i) {
    c->note[i] = kTriads[a][i] + shift;
    // The next place for this note of B above the fifth of A.
    int n = kTriads[b][i];
    while (n <= kTriads[a][2]) n += 12;
    while (n > kTriads[a][2] + 12) n -= 12;
    int j = 3 + i;
    while (j > 3 && c->note[j - 1] > n + shift) {
      c->note[j] = c->note[j - 1];
      --j;
    }
    c->note[j] = n + shift;
  }
  c->shift = shift;
}

// The chord playing at a tick.
inline void ChordAt(int scale, uint32_t tick, Chord* c) {
  int progression = scale - kNumPlainScales;
  if (progression >= PROGRESSION_MACHINE) {
    static const uint8_t kSeven[7] = {
      TRIAD_C, TRIAD_EM, TRIAD_AM, TRIAD_G, TRIAD_C, TRIAD_BM, TRIAD_AM };
    static const uint8_t kEleven[11] = {
      TRIAD_D, TRIAD_D, TRIAD_G, TRIAD_D, TRIAD_EM, TRIAD_G, TRIAD_D,
      TRIAD_BM, TRIAD_G, TRIAD_D, TRIAD_EM };
    uint32_t bar = tick / kTicksPerBar;
    int a = kSeven[bar % 7];
    int b = kEleven[bar % 11];
    BuildChord(a, a == b ? static_cast<int>(TRIAD_D) : b, 0, c);
    c->start = static_cast<int32_t>(bar * kTicksPerBar);
    c->length = kTicksPerBar;
    return;
  }
  enum { VERSE, CHORUS, CLIMAX, CODA };
  static const uint8_t kSections[4][4][2] = {
    { { TRIAD_C, TRIAD_D }, { TRIAD_EM, TRIAD_D },
      { TRIAD_AM, TRIAD_G }, { TRIAD_BM, TRIAD_D } },
    { { TRIAD_AM, TRIAD_G }, { TRIAD_C, TRIAD_D },
      { TRIAD_G, TRIAD_D }, { TRIAD_EM, TRIAD_BM } },
    // A tone up (Bm+A, D+E, A+E), then Bm+D, in both keys, leads home.
    { { TRIAD_AM, TRIAD_G }, { TRIAD_C, TRIAD_D },
      { TRIAD_G, TRIAD_D }, { TRIAD_BM, TRIAD_D } },
    { { TRIAD_C, TRIAD_D }, { TRIAD_AM, TRIAD_G },
      { TRIAD_G, TRIAD_D }, { TRIAD_C, TRIAD_G } },
  };
  static const uint8_t kSong[8] = {
    VERSE, VERSE, CHORUS, VERSE, CLIMAX, VERSE, CHORUS, CODA };
  uint32_t slot = tick / (2 * kTicksPerBar);
  int section = progression == PROGRESSION_VERSE ? VERSE
      : (progression == PROGRESSION_CHORUS ? CHORUS : kSong[(slot >> 2) & 7]);
  int i = slot & 3;
  BuildChord(kSections[section][i][0], kSections[section][i][1],
             section == CLIMAX && i < 3 ? 2 : 0, c);
  c->start = static_cast<int32_t>(slot * 2 * kTicksPerBar);
  c->length = 2 * kTicksPerBar;
}

// The part of a lane, from the rates (0..kNumRates-1, rising). Equal rates:
// the lower lane is the faster one.
inline Part LanePart(int lane, const int* rate) {
  if (lane == 0) return PART_BASS;
  int faster = 0;
  for (int l = 1; l < kNumLanes; ++l) {
    if (rate[l] > rate[lane] || (rate[l] == rate[lane] && l < lane)) ++faster;
  }
  return faster == 0 ? PART_ARP : (faster == 1 ? PART_LEAD : PART_PAD);
}

}  // namespace rain

#endif  // RAIN_HARMONY_H_
