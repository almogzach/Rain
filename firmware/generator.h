// Rain — the random generator (MIT License).
//
// Marbles-style: a clock (TRIG jack, or an internal tempo) drives four lanes.
// On each of its steps a lane plays a note with a chance set by its DENSITY;
// the note is drawn at random around the lane's register and quantized to
// the scale. The random draws go through a DEJA VU loop (after Marbles and
// the Music Thing Turing Machine): LOCK below noon recycles them (fully
// locked at noon: the same loop of LENGTH steps repeats), above noon it
// shuffles the locked values.
//
// SCALE steps 13-16 (beta 20) are moving harmonies (harmony.h) instead of a
// scale: the lanes play the bass, an arpeggio, a lead and a pad of its chords.
//
// Play and stop (beta 8): MODE + LOAD stops and starts the notes. A clock at
// TRIG also starts them, from its first pulse, and they stop when it stops;
// only MODE + LOAD starts the internal tempo. Stopped by hand, the generator
// waits for the hand, whatever the clock does. Every start plays the loops
// from their first step.
//
// Pure logic, run once per 1 ms block (also on the host tests).

#ifndef RAIN_GENERATOR_H_
#define RAIN_GENERATOR_H_

#include "stmlib/stmlib.h"

#include "rain/harmony.h"
#include "rain/rain_params.h"

namespace rain {

struct GeneratorLaneParams {
  float density;     // 0..1 (under kLaneOffBelow: the lane is off)
  float range;       // 0..1
  int rate;          // 0..kNumRates-1
  int register_;     // 0..kNumRegisters-1 (2 = no shift)
};

struct GeneratorParams {
  GeneratorLaneParams lane[kNumLanes];
  float root;        // MIDI note (PITCH + V/OCT), semitone steps
  int scale;
  float steps;       // 0..1
  float lock;        // 0..1 (noon = locked)
  bool hold;         // FREEZE button: locked whatever LOCK says
  int length;        // 0..kNumLengths-1
  float jitter;      // 0..1
  float tempo;       // 0..1: internal tempo
  int tempo_ratio;   // 0..kNumTempoRatios-1: external clock ratio
  float dynamics;    // 0..1
  float gate;        // 0..1
  float scatter;     // 0..1
  bool clock_edge;   // TRIG rising edge this block
};

struct NoteEvent {
  bool on;
  float note;        // MIDI
  float velocity;    // 0..1 (1 = loudest)
  float pan;         // -1..1
  int32_t gate;      // blocks (ms) the note is held
};

const float kLaneOffBelow = 0.02f;
const float kInternalTempoMin = 30.0f;   // BPM, 8th-note ticks
const float kInternalTempoMax = 180.0f;
const int32_t kMinClockInterval = 8;     // blocks (ms)
const int32_t kMaxClockInterval = 4000;
const int32_t kMinGateBlocks = 12;

// Default stereo position of each lane.
const float kLanePan[kNumLanes] = { -0.35f, 0.35f, -0.15f, 0.2f };

const uint32_t kDefaultSeed = 0x9e3779b9u;  // preset 1's

class Generator {
 public:
  Generator() { }
  ~Generator() { }

  void Init(uint32_t seed = kDefaultSeed);

  // A preset was loaded: at the next block, the loops are drawn again from
  // the preset's seed (the clock keeps running). Safe from the main loop.
  inline void RequestReseed(uint32_t seed) {
    reseed_value_ = seed;
    reseed_ = true;
  }

  // Power-on: stopped until a clock or RequestPlayToggle(). Before the audio
  // starts (after Init, which leaves the generator playing).
  inline void WaitForClock() {
    playing_ = false;
    wait_for_clock_ = true;
  }
  // MODE + LOAD: stop or start, at the next block. Safe from the SysTick.
  inline void RequestPlayToggle() { toggle_ = true; }
  inline bool playing() const { return playing_; }

  // One block: advances the clock, returns the note-ons of this block.
  void Process(const GeneratorParams& p, NoteEvent* events);

  // Clock.
  inline bool external() const { return external_; }
  // Duration of one tick (ms), internal or external (with its ratio).
  inline float tick_ms() const { return tick_ms_; }
  inline uint32_t ticks() const { return ticks_; }

  // Loop state (tests).
  inline int lane_step(int l) const { return static_cast<int>(last_step_[l]); }

  // Rates and loop lengths.
  static void Rate(int index, int* num, int* den);
  static int Length(int index);
  static void TempoRatio(int index, int* num, int* den);

  // Test hook: deterministic random values.
  void Seed(uint32_t seed) { rng_ = seed ? seed : 1; }

 private:
  struct Entry {
    uint16_t trigger;
    uint16_t pitch_a;
    uint16_t pitch_b;
    uint16_t jitter;
    uint16_t velocity;
    uint16_t pan;
  };

  inline uint32_t Next() {
    // xorshift32
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return rng_;
  }
  inline uint16_t Next16() { return static_cast<uint16_t>(Next() >> 16); }
  inline float NextFloat() {
    return static_cast<float>(Next() >> 8) * (1.0f / 16777216.0f);
  }

  void Reseed(uint32_t seed);
  void UpdateClock(const GeneratorParams& p);
  void Start();
  void Stop(bool wait_for_clock);
  Entry Draw(int lane, uint32_t step, const GeneratorParams& p);
  void MakeNote(int lane, const Entry& e, const GeneratorParams& p,
                float step_ms, NoteEvent* event);
  // The same under a moving harmony: the lane's part of the chord.
  void MakePartNote(int lane, uint64_t step, int num, int den, const Entry& e,
                    const GeneratorParams& p, float step_ms, NoteEvent* event);
  void FinishNote(int lane, const Entry& e, const GeneratorParams& p,
                  float note, float gate, NoteEvent* event);

  uint32_t rng_;
  volatile bool reseed_;
  volatile uint32_t reseed_value_;

  // Play / stop.
  volatile bool toggle_;
  volatile bool playing_;
  bool wait_for_clock_;   // stopped, and a clock starts it (not after a stop
                          // by hand)
  bool wait_for_edge_;    // started by hand under a clock: from its next pulse
  int last_lead_;         // semitones from the root
  bool first_step_[kNumLanes];  // just started: the current step plays too

  // Clock: an integer tick count plus the phase within the tick.
  bool external_;
  int32_t since_edge_;
  int32_t edges_;
  float period_;          // external clock period (blocks)
  uint32_t ticks_;        // ticks counted (external edges or internal)
  float phase_;           // 0..1 within the current tick
  float tick_ms_;
  int ratio_num_;
  int ratio_den_;

  // Lanes.
  uint64_t last_step_[kNumLanes];
  int last_rate_[kNumLanes];
  int last_ratio_;
  bool step_valid_[kNumLanes];
  Entry loop_[kNumLanes][kMaxLoop];
  NoteEvent pending_[kNumLanes];
  int32_t pending_delay_[kNumLanes];

  DISALLOW_COPY_AND_ASSIGN(Generator);
};

}  // namespace rain

#endif  // RAIN_GENERATOR_H_
