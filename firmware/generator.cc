// Rain — the random generator (MIT License).

#include "rain/generator.h"

#include <cmath>
#include <cstring>

#include "poly4/dsp/dsp_util.h"
#include "rain/scales.h"

namespace rain {

using poly4::ExpMap;
using poly4::RoundToInt;

/* static */
void Generator::Rate(int index, int* num, int* den) {
  // Steps per clock tick, slow (left) to fast (right); x1 just past noon.
  static const uint8_t kRate[kNumRates][2] = {
    { 1, 16 }, { 1, 8 }, { 1, 6 }, { 1, 4 }, { 1, 3 }, { 1, 2 },
    { 1, 1 }, { 3, 2 }, { 2, 1 }, { 3, 1 }, { 4, 1 }, { 6, 1 },
  };
  CONSTRAIN(index, 0, kNumRates - 1);
  *num = kRate[index][0];
  *den = kRate[index][1];
}

/* static */
int Generator::Length(int index) {
  static const uint8_t kLength[kNumLengths] = {
    1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16 };
  CONSTRAIN(index, 0, kNumLengths - 1);
  return kLength[index];
}

/* static */
void Generator::TempoRatio(int index, int* num, int* den) {
  static const uint8_t kRatio[kNumTempoRatios][2] = {
    { 1, 4 }, { 1, 3 }, { 1, 2 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 1 },
  };
  CONSTRAIN(index, 0, kNumTempoRatios - 1);
  *num = kRatio[index][0];
  *den = kRatio[index][1];
}

void Generator::Init(uint32_t seed) {
  external_ = false;
  since_edge_ = kMaxClockInterval + 1;
  edges_ = 0;
  period_ = 500.0f;
  ticks_ = 0;
  phase_ = 0.0f;
  tick_ms_ = 400.0f;
  ratio_num_ = ratio_den_ = 1;
  last_ratio_ = -1;
  reseed_ = false;
  reseed_value_ = seed;
  toggle_ = false;
  playing_ = true;
  wait_for_clock_ = false;
  wait_for_edge_ = false;
  last_lead_ = 2;
  for (int l = 0; l < kNumLanes; ++l) {
    last_step_[l] = 0;
    last_rate_[l] = -1;
    step_valid_[l] = false;
    first_step_[l] = false;
  }
  Reseed(seed);
}

// From the top of the loops: the first step plays at once, or on the next
// pulse of a running clock.
void Generator::Start() {
  playing_ = true;
  wait_for_clock_ = false;
  wait_for_edge_ = external_;
  ticks_ = 0;
  phase_ = 0.0f;
  last_lead_ = 2;
  for (int l = 0; l < kNumLanes; ++l) {
    first_step_[l] = true;
  }
}

void Generator::Stop(bool wait_for_clock) {
  playing_ = false;
  wait_for_clock_ = wait_for_clock;
  wait_for_edge_ = false;
  for (int l = 0; l < kNumLanes; ++l) {
    pending_[l].on = false;
  }
}

void Generator::Reseed(uint32_t seed) {
  rng_ = seed ? seed : 1;
  for (int l = 0; l < kNumLanes; ++l) {
    pending_[l].on = false;
    pending_delay_[l] = 0;
    for (int i = 0; i < kMaxLoop; ++i) {
      Entry& e = loop_[l][i];
      e.trigger = Next16();
      e.pitch_a = Next16();
      e.pitch_b = Next16();
      e.jitter = Next16();
      e.velocity = Next16();
      e.pan = Next16();
    }
  }
}

void Generator::UpdateClock(const GeneratorParams& p) {
  // External clock on TRIG: present after two edges at a plausible interval,
  // gone when it stops for more than about two periods.
  ++since_edge_;
  bool edge = p.clock_edge;
  if (edge && !playing_ && wait_for_clock_) {
    // The clock starts: play from this very pulse, at the last known period
    // until the second pulse gives the new one.
    since_edge_ = 0;
    edges_ = 0;
    Start();
    external_ = true;
    wait_for_edge_ = false;
    ticks_ = static_cast<uint32_t>(-1);  // this pulse makes it 0
  } else if (edge) {
    int32_t interval = since_edge_;
    since_edge_ = 0;
    if (interval >= kMinClockInterval && interval <= kMaxClockInterval) {
      float i = static_cast<float>(interval);
      if (edges_ > 0 && fabsf(i - period_) < 0.3f * period_) {
        period_ += 0.25f * (i - period_);
      } else {
        period_ = i;
      }
      ++edges_;
    } else {
      edges_ = 0;
    }
    if (edges_ >= 2) {
      external_ = true;
    }
  }
  if (external_) {
    float limit = period_ * 2.2f + 30.0f;
    if (edges_ == 0 || limit > static_cast<float>(kMaxClockInterval)) {
      limit = static_cast<float>(kMaxClockInterval);
    }
    if (static_cast<float>(since_edge_) > limit) {
      external_ = false;
      edges_ = 0;
      // Not on to the internal tempo: that one starts by hand.
      if (playing_) Stop(true);
    }
  }

  if (external_) {
    TempoRatio(p.tempo_ratio, &ratio_num_, &ratio_den_);
    if (edge) {
      if (wait_for_edge_) {
        wait_for_edge_ = false;
        ticks_ = 0;
      } else {
        ++ticks_;
      }
      phase_ = 0.0f;
    } else {
      phase_ += 1.0f / period_;
      if (phase_ > 0.999f) phase_ = 0.999f;  // wait for the next edge
    }
    tick_ms_ = period_ * static_cast<float>(ratio_den_) /
        static_cast<float>(ratio_num_);
  } else if (playing_) {
    // Stopped, the last tick stays: the echoes fading out keep their time.
    ratio_num_ = ratio_den_ = 1;
    float bpm = ExpMap(p.tempo, kInternalTempoMin, kInternalTempoMax);
    tick_ms_ = 30000.0f / bpm;  // 8th notes
    phase_ += 1.0f / tick_ms_;
    while (phase_ >= 1.0f) {
      phase_ -= 1.0f;
      ++ticks_;
    }
  }
}

Generator::Entry Generator::Draw(int lane, uint32_t step,
                                 const GeneratorParams& p) {
  int length = Length(p.length);
  int index = static_cast<int>(step % static_cast<uint32_t>(length));
  Entry* loop = loop_[lane];
  // LOCK: 7 o'clock fresh values only; towards noon more and more of the
  // loop's values come back; noon (and the FREEZE button) locked; past noon
  // the locked values play in a shuffled order.
  float lock = p.lock;
  CONSTRAIN(lock, 0.0f, 1.0f);
  float recycle = 1.0f;
  float shuffle = 0.0f;
  if (!p.hold) {
    if (lock < 0.45f) {
      recycle = lock / 0.45f;
    } else if (lock > 0.55f) {
      shuffle = (lock - 0.55f) / 0.45f;
    }
  }
  if (recycle < 1.0f && NextFloat() >= recycle) {
    Entry& e = loop[index];
    e.trigger = Next16();
    e.pitch_a = Next16();
    e.pitch_b = Next16();
    e.jitter = Next16();
    e.velocity = Next16();
    e.pan = Next16();
    return e;
  }
  if (shuffle > 0.0f && NextFloat() < shuffle) {
    int other = static_cast<int>(Next() % static_cast<uint32_t>(length));
    return loop[other];
  }
  return loop[index];
}

void Generator::MakeNote(int lane, const Entry& e, const GeneratorParams& p,
                         float step_ms, NoteEvent* event) {
  const GeneratorLaneParams& lp = p.lane[lane];
  event->on = false;
  if (lp.density < kLaneOffBelow) return;
  // Chance to play: DENSITY (a slight curve: the upper half is busier).
  float chance = lp.density * (0.6f + 0.4f * lp.density);
  if (static_cast<float>(e.trigger) * (1.0f / 65536.0f) >= chance) return;

  int8_t notes[7];
  int count = ActiveNotes(p.scale, p.steps, notes);
  // Triangular distribution around the register: RANGE reaches two octaves
  // of scale degrees each way at full.
  float x = static_cast<float>(e.pitch_a + e.pitch_b) * (1.0f / 65536.0f) - 1.0f;
  float range = lp.range;
  CONSTRAIN(range, 0.0f, 1.0f);
  int degree = RoundToInt(x * range * 2.0f * static_cast<float>(count));
  float note = p.root + 36.0f + 12.0f * static_cast<float>(lp.register_ - 2) +
      static_cast<float>(DegreeToSemitones(notes, count, degree));
  FinishNote(lane, e, p, note, p.gate * step_ms, event);
}

void Generator::FinishNote(int lane, const Entry& e, const GeneratorParams& p,
                           float note, float gate, NoteEvent* event) {
  while (note > 108.0f) note -= 12.0f;
  while (note < 24.0f) note += 12.0f;

  float u_velocity = static_cast<float>(e.velocity) * (1.0f / 65536.0f);
  float u_pan = static_cast<float>(e.pan) * (1.0f / 65536.0f) - 0.5f;
  float pan = kLanePan[lane] + p.scatter * u_pan * 1.4f;
  CONSTRAIN(pan, -1.0f, 1.0f);
  if (gate < static_cast<float>(kMinGateBlocks)) {
    gate = static_cast<float>(kMinGateBlocks);
  }

  event->on = true;
  event->note = note;
  event->velocity = 1.0f - p.dynamics * u_velocity;
  event->pan = pan;
  event->gate = static_cast<int32_t>(gate);
}

void Generator::MakePartNote(int lane, uint64_t step, int num, int den,
                             const Entry& e, const GeneratorParams& p,
                             float step_ms, NoteEvent* event) {
  const GeneratorLaneParams& lp = p.lane[lane];
  event->on = false;
  if (lp.density < kLaneOffBelow) return;
  int rates[kNumLanes];
  for (int l = 0; l < kNumLanes; ++l) rates[l] = p.lane[l].rate;
  Part part = LanePart(lane, rates);

  // Where the step falls, in ticks (the lane's rate: num steps in den ticks).
  uint64_t at = step * static_cast<uint64_t>(den);
  Chord chord;
  ChordAt(p.scale, static_cast<uint32_t>(at / num), &chord);
  // Steps of this lane since the chord came in.
  uint64_t first = (static_cast<uint64_t>(chord.start) * num + den - 1) / den;
  int index = static_cast<int>(step - first);

  // STEPS past noon: triad A alone, no passing notes.
  bool plain = p.steps >= 0.5f;
  int count = plain ? 3 : kChordNotes;
  float range = lp.range;
  CONSTRAIN(range, 0.0f, 1.0f);
  float a = static_cast<float>(e.pitch_a) * (1.0f / 65536.0f);
  float b = static_cast<float>(e.pitch_b) * (1.0f / 65536.0f);

  float chance = lp.density * (0.6f + 0.4f * lp.density);
  float accent = 1.0f;
  int offset = 0;
  switch (part) {
    case PART_BASS:
      // The root of triad A, always as the chord comes in; RANGE brings its
      // fifth and octave.
      offset = chord.note[0];
      if (index == 0) {
        chance = 1.0f;
      } else if (a < 0.4f * range) {
        offset = chord.note[2];
      } else if (a > 1.0f - 0.4f * range) {
        offset += 12;
      }
      break;
    case PART_ARP:
      {
        // Down the chord from the top, over and over from each chord's start:
        // six notes against the bar's 8 or 16 steps. The top note always
        // plays, and loudest; DENSITY fills in the others. RANGE: how many
        // notes, from the top (noon and above: all).
        int notes = 1 + RoundToInt(
            (range < 0.5f ? 2.0f * range : 1.0f) * static_cast<float>(count - 1));
        int i = index % notes;
        offset = chord.note[count - 1 - i];
        chance = i == 0 ? 1.0f : 2.0f * chance;
        accent = i == 0 ? 1.0f : 0.4f;
      }
      break;
    case PART_LEAD:
      {
        // One of the arpeggio's top notes, an octave down (RANGE: only the
        // top one .. the top three), never a tritone or a semitone over the
        // bass. Off the beat, at times a scale step from the last note.
        int picks = 1 + RoundToInt((range < 0.5f ? 2.0f * range : 1.0f) * 2.0f);
        int pick = static_cast<int>(a * static_cast<float>(picks));
        offset = chord.note[2] - 12;  // the fifth, if nothing else fits
        for (int i = 0; i < 3; ++i) {
          int n = chord.note[count - 1 - (pick + i) % 3];
          int over = (n - chord.note[0]) % 12;
          if (over != 6 && over != 1) {
            offset = n - 12;
            break;
          }
        }
        bool on_beat = at % static_cast<uint64_t>(2 * num) == 0;
        if (!on_beat && !plain && b < range) {
          int8_t scale[7];
          int size = ActiveNotes(kLydian, 0.0f, scale);
          // The scale note next to the last one, towards the new pick.
          int direction = offset >= last_lead_ ? 1 : -1;
          for (int n = last_lead_ + direction; n != last_lead_ + 4 * direction;
               n += direction) {
            int pc = ((n - chord.shift) % 12 + 12) % 12;
            bool in_scale = false;
            for (int i = 0; i < size; ++i) in_scale = in_scale || scale[i] == pc;
            int over = ((n - chord.note[0]) % 12 + 12) % 12;
            if (in_scale && over != 6 && over != 1) {
              offset = n;
              break;
            }
          }
        }
      }
      break;
    default:
      {
        // The pad wanders over the whole chord, as the lanes do over a scale.
        int degree = RoundToInt(
            (a + b - 1.0f) * range * 2.0f * static_cast<float>(count));
        int centre = degree + count / 2;
        int octaves = 0;
        while (centre < 0) { centre += count; --octaves; }
        while (centre >= count) { centre -= count; ++octaves; }
        offset = chord.note[centre] + 12 * octaves;
      }
      break;
  }
  if (static_cast<float>(e.trigger) * (1.0f / 65536.0f) >= chance) return;
  if (part == PART_LEAD) last_lead_ = offset;

  // No note is held into the next chord.
  float ticks_left = static_cast<float>(chord.start + chord.length) -
      static_cast<float>(at) / static_cast<float>(num);
  float left = ticks_left * tick_ms_;
  float gate = p.gate * step_ms;
  if (gate > left) gate = left;
  float note = p.root + 36.0f + 12.0f * static_cast<float>(lp.register_ - 2) +
      static_cast<float>(offset);
  FinishNote(lane, e, p, note, gate, event);
  event->velocity *= accent;
}

void Generator::Process(const GeneratorParams& p, NoteEvent* events) {
  if (reseed_) {
    reseed_ = false;
    Reseed(reseed_value_);
  }
  if (toggle_) {
    toggle_ = false;
    if (playing_) {
      Stop(false);
    } else {
      Start();
    }
  }
  UpdateClock(p);
  if (!playing_ || wait_for_edge_) {
    for (int l = 0; l < kNumLanes; ++l) events[l].on = false;
    return;
  }
  int ratio_key = external_ ? p.tempo_ratio : -1;
  bool ratio_changed = ratio_key != last_ratio_;
  last_ratio_ = ratio_key;

  for (int l = 0; l < kNumLanes; ++l) {
    events[l].on = false;
    // Jittered notes wait here.
    if (pending_[l].on) {
      if (--pending_delay_[l] <= 0) {
        events[l] = pending_[l];
        pending_[l].on = false;
      }
    }

    int num, den;
    Rate(p.lane[l].rate, &num, &den);
    uint64_t n = static_cast<uint64_t>(num) * static_cast<uint64_t>(ratio_num_);
    uint64_t d = static_cast<uint64_t>(den) * static_cast<uint64_t>(ratio_den_);
    uint64_t position = (static_cast<uint64_t>(ticks_) << 16) +
        static_cast<uint64_t>(phase_ * 65536.0f);
    if (l == 0 && p.scale == kNumPlainScales + PROGRESSION_MACHINE) {
      // MACHINE: the bass answers a tick after the chord.
      uint64_t late = (static_cast<uint64_t>(ratio_den_) << 16) / ratio_num_;
      if (position < late) continue;
      position -= late;
    }
    uint64_t step = (position * n) / (d << 16);
    bool first = first_step_[l];
    if (first) {
      first_step_[l] = false;
      step_valid_[l] = true;
      last_rate_[l] = p.lane[l].rate;
    } else if (!step_valid_[l] || p.lane[l].rate != last_rate_[l] || ratio_changed ||
        step < last_step_[l]) {
      // New rate or ratio: continue from here without a note.
      step_valid_[l] = true;
      last_rate_[l] = p.lane[l].rate;
      last_step_[l] = step;
      continue;
    }
    if (step == last_step_[l] && !first) continue;
    last_step_[l] = step;

    float step_ms = tick_ms_ * static_cast<float>(den) / static_cast<float>(num);
    Entry e = Draw(l, static_cast<uint32_t>(step), p);
    NoteEvent note;
    if (IsProgression(p.scale)) {
      MakePartNote(l, step, num, den, e, p, step_ms, &note);
    } else {
      MakeNote(l, e, p, step_ms, &note);
    }
    if (!note.on) continue;
    // JITTER: up to 45% of a step late.
    int32_t delay = static_cast<int32_t>(
        p.jitter * p.jitter * static_cast<float>(e.jitter) * (1.0f / 65536.0f) *
        0.45f * step_ms);
    if (delay <= 0 && !events[l].on) {
      events[l] = note;
    } else {
      if (pending_[l].on && !events[l].on) {
        events[l] = pending_[l];  // a late note never gets lost
      }
      pending_[l] = note;
      pending_delay_[l] = delay > 0 ? delay : 1;
    }
  }
}

}  // namespace rain
