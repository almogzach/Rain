// Rain — the eight factory presets (MIT License).
//
// A preset is a whole sound: the four lanes, the generator and the effects.
// The panel keeps eight of them (FREEZE held + POSITION browses, see ui.h);
// a slot the user never saved into plays its factory preset from here, so
// a later firmware can improve the factory presets without touching saves.

#ifndef RAIN_PRESETS_H_
#define RAIN_PRESETS_H_

#include "stmlib/stmlib.h"

#include "rain/state.h"

namespace rain {

const int kNumPresets = 8;

// Writes factory preset n (0..7) into the sound of *s: lanes, globals and
// the reverse switch. The panel position (screen, lane, page), octave lock,
// hold and freeze are left as they are.
void FactoryPreset(int n, State* s);

// Its name (the manual's), and the generator seed it starts its loops from:
// each preset plays the same opening phrase every time it is loaded.
const char* PresetName(int n);
uint32_t PresetSeed(int n);

// Knob values for musical units.
float TempoValue(float bpm);            // 30 .. 180 BPM
float DecayValue(float seconds);        // 0.8 .. 20 s
float PredelayValue(float ms);          // 0 .. 120 ms
// The STEPS value that keeps `notes` of a scale of `size` notes.
float StepsValue(int notes, int size);

}  // namespace rain

#endif  // RAIN_PRESETS_H_
