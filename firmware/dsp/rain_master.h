// Rain — master section (MIT License). Overcast's master (poly4/dsp/master.h)
// with a new tape stage (beta 7, below).
//
// stereo width (mid/side) -> volume (0.5 = unity, up to +6 dB) -> tape
// (soft saturation above a threshold, head loss and a little hiss; bypassed
// at 0) -> DJ filter
// (low-pass below noon, high-pass above, off around noon) -> transparent
// look-ahead peak limiter (-1 dBFS, 1 ms look-ahead, 150 ms release). The
// limiter only acts on peaks: below the threshold the signal is untouched,
// so even full volume never clips.
// With the outputs split (beta 18: dry left, effects right) the width stage,
// which would mix them together again, is bypassed, and each side has its own
// limiter gain, so that loud effects do not dip the dry out.

#ifndef RAIN_DSP_RAIN_MASTER_H_
#define RAIN_DSP_RAIN_MASTER_H_

#include "stmlib/stmlib.h"
#include "stmlib/dsp/filter.h"

#include "stmlib/utils/random.h"

#include "poly4/dsp/dsp_util.h"

namespace rain {

using poly4::StereoFrame;
using poly4::kBlockSize;
using poly4::kSampleRate;
using poly4::ExpMap;
using poly4::FastExp2;
using poly4::KneeClip;
using poly4::OnePoleCoefficient;

struct MasterParams {
  float volume;   // 0..1 (0.5 = unity, 1 = +6 dB)
  float width;    // 0..1 (0.5 = unity)
  float filter;   // 0..1 (< 0.47 low-pass, > 0.53 high-pass)
  float tape;     // 0..1 (0 = clean, bypassed)
};

const float kMasterLimiterThreshold = 0.891f;  // -1 dBFS
// Tape: the driven signal is linear up to this level (-6 dBFS).
const float kTapeKnee = 0.5f;

// Host probe builds (-DPOLY4_PROBES): peak of the driven signal into the
// tape's saturator (above kTapeKnee it saturates).
#ifdef POLY4_PROBES
extern float g_tape_drive_peak;
#define RAIN_TAPE_PROBE(x) do { if ((x) > g_tape_drive_peak) g_tape_drive_peak = (x); } while (0)
#else
#define RAIN_TAPE_PROBE(x)
#endif

class Master {
 public:
  Master() { }
  ~Master() { }

  void Init() {
    for (int c = 0; c < 2; ++c) {
      filter_[c].Init();
    }
    filter_log_hz_ = 14.0f;
    filter_cutoff_ = 0.45f;
    lp_amount_ = hp_amount_ = 0.0f;
    tape_amount_ = 0.0f;
    tape_lp_[0] = tape_lp_[1] = 0.0f;
    volume_ = 1.0f;
    gain_[0] = gain_[1] = 1.0f;
    previous_target_[0] = previous_target_[1] = 1.0f;
    gain_reduction_ = 0.0f;
    for (size_t n = 0; n < kBlockSize; ++n) {
      delayed_[n].l = delayed_[n].r = 0.0f;
    }
  }

  // Processes a block in place (output delayed by one block). split: 0 =
  // the sides are one stereo mix, 1 = two separate signals.
  void Process(const MasterParams& p, StereoFrame* io, size_t size,
               float split = 0.0f) {
    float inverse_size = 1.0f / static_cast<float>(size);

    // --- Width.
    float side_gain = 2.0f * p.width;
    side_gain += (1.0f - side_gain) * split;

    // --- Volume: linear gain 0 .. 2 (noon = unity), ramped.
    float volume_target = 2.0f * p.volume;
    CONSTRAIN(volume_target, 0.0f, 2.0f);
    float volume = volume_;
    float volume_step = (volume_target - volume_) * inverse_size;
    volume_ = volume_target;

    // --- Tape (beta 7). Below a threshold the tape stage is linear, at unity
    // gain: quiet and normal levels pass untouched at any setting, and moving
    // the knob does not change their level. Above the threshold the signal
    // bends softly into saturation (KneeClip), up to a ceiling 6 dB above it.
    // The threshold falls as TAPE goes up: -6 dBFS just past 0, -12 dBFS at
    // noon, -18 dBFS fully right (drive 0 .. +12 dB). Head loss 16 kHz ->
    // 6 kHz and hiss up to -66 dBFS; faded in over the first 10% of the knob.
    // (Overcast's tape had no linear region and turned quiet signals up by
    // up to 6 dB.)
    float tape = p.tape;
    CONSTRAIN(tape, 0.0f, 1.0f);
    float drive = FastExp2(2.0f * tape);
    float inverse_drive = 1.0f / drive;
    float tape_target = tape * 10.0f;
    CONSTRAIN(tape_target, 0.0f, 1.0f);
    float tape_amount = tape_amount_;
    float tape_step = (tape_target - tape_amount_) * inverse_size;
    tape_amount_ = tape_target;
    float head_loss = OnePoleCoefficient(
        kSampleRate / (6.2831853f * ExpMap(tape, 16000.0f, 6000.0f)));
    float hiss = 0.0005f * tape;

    // --- DJ filter (2-pole SVF, Q 0.75), cutoff smoothed in octaves.
    float f = p.filter;
    float lp_target = 0.0f, hp_target = 0.0f;
    float target_log_hz;
    if (f < 0.5f) {
      float x = f / 0.47f;
      CONSTRAIN(x, 0.0f, 1.0f);
      target_log_hz = 5.9f + (13.8f - 5.9f) * x;   // 60 Hz .. 14.3 kHz
      lp_target = (0.47f - f) / 0.05f;
    } else {
      float x = (f - 0.53f) / 0.47f;
      CONSTRAIN(x, 0.0f, 1.0f);
      target_log_hz = 3.9f + (12.3f - 3.9f) * x;   // 15 Hz .. 5 kHz
      hp_target = (f - 0.53f) / 0.05f;
    }
    CONSTRAIN(lp_target, 0.0f, 1.0f);
    CONSTRAIN(hp_target, 0.0f, 1.0f);
    filter_log_hz_ += 0.1f * (target_log_hz - filter_log_hz_);
    float cutoff = FastExp2(filter_log_hz_) / kSampleRate;
    CONSTRAIN(cutoff, 0.0002f, 0.45f);
    filter_cutoff_ = cutoff;
    float lp_amount = lp_amount_;
    float lp_step = (lp_target - lp_amount_) * inverse_size;
    float hp_amount = hp_amount_;
    float hp_step = (hp_target - hp_amount_) * inverse_size;
    lp_amount_ = lp_target;
    hp_amount_ = hp_target;

    // The filter only runs while it is (or is becoming) audible. It starts
    // from rest, faded in from 0%, so engaging it never clicks.
    bool filter_active = lp_amount > 0.0f || hp_amount > 0.0f ||
        lp_target > 0.0f || hp_target > 0.0f;
    if (!filter_active) {
      filter_[0].Init();
      filter_[1].Init();
    } else {
      filter_[0].set_f_q<stmlib::FREQUENCY_ACCURATE>(filter_cutoff_, 0.75f);
      filter_[1].set(filter_[0]);
    }
    float peak[2] = { 0.0f, 0.0f };
    for (size_t n = 0; n < size; ++n) {
      tape_amount += tape_step;
      volume += volume_step;
      lp_amount += lp_step;
      hp_amount += hp_step;
      float mid = 0.5f * (io[n].l + io[n].r);
      float side = 0.5f * (io[n].l - io[n].r) * side_gain;
      float l = (mid + side) * volume;
      float r = (mid - side) * volume;
      if (tape_amount > 0.0f) {
        float d_l = l * drive;
        float d_r = r * drive;
        RAIN_TAPE_PROBE(fabsf(d_l) > fabsf(d_r) ? fabsf(d_l) : fabsf(d_r));
        tape_lp_[0] += head_loss * (KneeClip(d_l, kTapeKnee) * inverse_drive - tape_lp_[0]);
        tape_lp_[1] += head_loss * (KneeClip(d_r, kTapeKnee) * inverse_drive - tape_lp_[1]);
        float t_l = tape_lp_[0] +
            hiss * static_cast<float>(stmlib::Random::GetSample()) * (1.0f / 32768.0f);
        float t_r = tape_lp_[1] +
            hiss * static_cast<float>(stmlib::Random::GetSample()) * (1.0f / 32768.0f);
        l += (t_l - l) * tape_amount;
        r += (t_r - r) * tape_amount;
      } else {
        tape_lp_[0] = l;
        tape_lp_[1] = r;
      }
      if (filter_active) {
        float lp_l, hp_l, lp_r, hp_r;
        filter_[0].Process<stmlib::FILTER_MODE_LOW_PASS,
                           stmlib::FILTER_MODE_HIGH_PASS>(l, &lp_l, &hp_l);
        filter_[1].Process<stmlib::FILTER_MODE_LOW_PASS,
                           stmlib::FILTER_MODE_HIGH_PASS>(r, &lp_r, &hp_r);
        l += (lp_l - l) * lp_amount + (hp_l - l) * hp_amount;
        r += (lp_r - r) * lp_amount + (hp_r - r) * hp_amount;
      }
      io[n].l = l;
      io[n].r = r;
      float a = fabsf(l);
      float b = fabsf(r);
      if (a > peak[0]) peak[0] = a;
      if (b > peak[1]) peak[1] = b;
    }

    // --- Look-ahead limiter. The block just computed is held back; the
    // previous block is output with a gain ramp that already respects the
    // peaks of both blocks.
    if (split <= 0.0f) {
      // One stereo image: one gain.
      peak[0] = peak[1] = peak[0] > peak[1] ? peak[0] : peak[1];
      if (previous_target_[1] < previous_target_[0]) {
        previous_target_[0] = previous_target_[1];
      } else {
        previous_target_[1] = previous_target_[0];
      }
    }
    float gain_end[2];
    for (int c = 0; c < 2; ++c) {
      float target = peak[c] > kMasterLimiterThreshold
          ? kMasterLimiterThreshold / peak[c] : 1.0f;
      gain_end[c] = gain_[c] + (1.0f - gain_[c]) * 0.0066f;  // ~150 ms
      if (previous_target_[c] < gain_end[c]) gain_end[c] = previous_target_[c];
      if (target < gain_end[c]) gain_end[c] = target;
      previous_target_[c] = target;
    }
    if (split <= 0.0f) {
      // Back from split: the sides meet over this block, without a step.
      gain_end[0] = gain_end[1] =
          gain_end[0] < gain_end[1] ? gain_end[0] : gain_end[1];
    }
    float gain_l = gain_[0], gain_r = gain_[1];
    float step_l = (gain_end[0] - gain_l) * inverse_size;
    float step_r = (gain_end[1] - gain_r) * inverse_size;
    gain_[0] = gain_end[0];
    gain_[1] = gain_end[1];
    gain_reduction_ = 1.0f - (gain_[0] < gain_[1] ? gain_[0] : gain_[1]);
    for (size_t n = 0; n < size; ++n) {
      gain_l += step_l;
      gain_r += step_r;
      StereoFrame current = io[n];
      float l = delayed_[n].l * gain_l;
      float r = delayed_[n].r * gain_r;
      CONSTRAIN(l, -1.0f, 1.0f);
      CONSTRAIN(r, -1.0f, 1.0f);
      io[n].l = l;
      io[n].r = r;
      delayed_[n] = current;
    }
  }

  inline float gain_reduction() const { return gain_reduction_; }

 private:
  stmlib::Svf filter_[2];
  float filter_log_hz_;
  float filter_cutoff_;
  float lp_amount_;
  float hp_amount_;
  float tape_amount_;
  float tape_lp_[2];
  float volume_;
  float gain_[2];
  float previous_target_[2];
  float gain_reduction_;
  StereoFrame delayed_[kBlockSize];

  DISALLOW_COPY_AND_ASSIGN(Master);
};

}  // namespace rain

#endif  // RAIN_DSP_RAIN_MASTER_H_
