// Rain — complete signal chain (MIT License).

#include "rain/dsp/rain_processor.h"

#include <cstring>

#include "poly4/resources.h"

namespace poly4 {

// Overcast keeps its sine table in CCM (poly4/dsp/processor.cc, not linked
// here): the same table for the shared engines and effects.
#ifdef TEST
float lut_sine_ram[kSineLutSize + 1];
#else
float lut_sine_ram[kSineLutSize + 1] __attribute__((section(".ccmdata")));
#endif

void InitSineTable() {
  memcpy(lut_sine_ram, lut_sine, sizeof(lut_sine_ram));
}

}  // namespace poly4

namespace rain {

using namespace poly4;

// The DX7 algorithm table (3 KB), shared by the four lanes, in CCM.
#ifdef TEST
static fm::Algorithms<6> dx_algorithms;
#else
static fm::Algorithms<6> dx_algorithms __attribute__((section(".ccmdata")));
#endif

void Processor::Init(uint8_t* delay_buffer, size_t delay_buffer_size,
                     int16_t* reverb_buffer, int16_t* predelay_buffer,
                     float* chorus_buffer, float* lane_buffers) {
  InitSineTable();
  dx_algorithms.Init();
  delay_buffer_ = delay_buffer;
  delay_buffer_size_ = delay_buffer_size;
  reverb_buffer_ = reverb_buffer;
  predelay_buffer_ = predelay_buffer;
  chorus_buffer_ = chorus_buffer;
  lane_buffers_ = lane_buffers;
  Reset();
  master_.Init();
  mute_ = false;
  mute_gain_ = 0.0f;
  mute_time_ = 0.004f;
  reset_ = false;
  playing_ = true;
  play_gain_ = 1.0f;
  load_ = 0.0f;
  shed_cooldown_ = 0;
  shed_count_ = 0;
  global_mix_ = 1.0f;
  split_ = 0.0f;
  peak_ = 0.0f;
}

void Processor::Reset() {
  for (int l = 0; l < kNumLanes; ++l) {
    lane_[l].Init(lane_buffers_ + l * kLaneBufferSize, &dx_algorithms);
  }
  chorus_.Init(chorus_buffer_);
  delay_.Init(delay_buffer_, delay_buffer_size_);
  reverb_.Init(reverb_buffer_, predelay_buffer_);
  delay_return_ = 0.0f;
  chorus_return_ = 0.0f;
  reverb_return_ = 0.0f;
  lanes_level_ = 0.0f;
  duck_ = 0.0f;
  // No routing for echoes and chorus until something has been sent.
  echo_to_chorus_ = 0.0f;
  echo_to_reverb_ = 0.0f;
  chorus_to_reverb_ = 0.0f;
  // Overcast's delay and chorus start fully dry and ramp to their mix over
  // their first block: here they always run fully wet, so settle them on
  // one silent block, or the first block after a reset (power-on, a preset
  // change) lets its send bus through dry, into the returns.
  for (size_t n = 0; n < kBlockSize; ++n) {
    delay_bus_[n].l = delay_bus_[n].r = 0.0f;
    chorus_bus_[n].l = chorus_bus_[n].r = 0.0f;
  }
  DelayParams settle_delay = { 8000.0f, 0.0f, 0.0f, 1.0f, 0.5f, false, false };
  delay_.Process(settle_delay, delay_bus_, kBlockSize);
  ChorusParams settle_chorus = { 0.0f, 0.0f, 0.5f, 0, 1.0f };
  chorus_.Process(settle_chorus, chorus_bus_, kBlockSize);
  for (int i = 0; i <= kNumLanes; ++i) {
    delay_energy_[i] = chorus_energy_[i] = 0.0f;
  }
}

void Processor::Process(const ProcessorParams& p, const ShortFrame* input,
                        ShortFrame* output, size_t size, float output_level) {
  if (reset_) {
    reset_ = false;
    Reset();
    split_ = p.split_outputs ? 1.0f : 0.0f;   // silent here: no crossfade
  }
  // 0. CPU governor: past kShedLoad, the quietest lane fades out.
  if (shed_cooldown_ > 0) --shed_cooldown_;
  if (load_ > kShedLoad && shed_cooldown_ == 0) {
    int quietest = -1;
    float level = kNothingToShed;
    for (int l = 0; l < kNumLanes; ++l) {
      float x = lane_[l].SheddableLevel();
      if (x < level) {
        level = x;
        quietest = l;
      }
    }
    if (quietest >= 0 && lane_[quietest].Shed()) {
      ++shed_count_;
      shed_cooldown_ = kShedCooldown;
    }
  }

  // 1. Lanes (each with its own filter and envelopes) and the audio input,
  // into the dry bus and, as much as each one sends, the effect buses. A
  // lane with no sends (or silent) renders straight into the dry bus; the
  // others render alone, then one pass per sample mixes them into all four
  // buses (sums kept in registers, each bus written once).
  const float kInputScale = 1.0f / 32768.0f;
  for (size_t n = 0; n < size; ++n) buffer_[n].l = buffer_[n].r = 0.0f;
  // Where the echoes and the chorus go next: averages of the later sends,
  // weighted by how much each lane (and the input) has been putting into the
  // delay lately (~0.5 s), into the chorus (~20 ms). A lane's loudness is its
  // envelope, squared.
  const float kDelayEnergyCoefficient = 0.002f;
  const float kChorusEnergyCoefficient = 0.05f;
  float inverse_size = 1.0f / static_cast<float>(size);
  float send_d[kNumLanes + 1], send_c[kNumLanes + 1], send_r[kNumLanes + 1];
  const StereoFrame* mixed[kNumLanes];
  float gain_d[kNumLanes], gain_c[kNumLanes], gain_r[kNumLanes];
  int num_mixed = 0;
  for (int l = 0; l <= kNumLanes; ++l) {
    float d = l < kNumLanes ? p.delay_send[l] : p.delay_send_input;
    float c = l < kNumLanes ? p.chorus_send[l] : p.chorus_send_input;
    float r = l < kNumLanes ? p.reverb_send[l] : p.reverb_send_input;
    CONSTRAIN(d, 0.0f, 1.0f);
    CONSTRAIN(c, 0.0f, 1.0f);
    CONSTRAIN(r, 0.0f, 1.0f);
    send_d[l] = d;
    send_c[l] = c;
    send_r[l] = r;
    if (l == kNumLanes) break;
    if ((d <= 0.0f && c <= 0.0f && r <= 0.0f) || lane_[l].Idle()) {
      // Render still switches the sound when asked.
      lane_[l].Render(p.lane[l], buffer_, size);
    } else {
      StereoFrame* out = lane_out_[l];
      for (size_t n = 0; n < size; ++n) out[n].l = out[n].r = 0.0f;
      lane_[l].Render(p.lane[l], out, size);
      mixed[num_mixed] = out;
      gain_d[num_mixed] = d * kLanesGain * kLaneDelayDrive;
      gain_c[num_mixed] = c * kLanesGain;
      gain_r[num_mixed] = r * kLanesGain;
      ++num_mixed;
    }
  }
  float in_d = send_d[kNumLanes], in_c = send_c[kNumLanes], in_r = send_r[kNumLanes];
  float input_energy = 0.0f;
  float lanes_energy = 0.0f;
  for (size_t n = 0; n < size; ++n) {
    float a = static_cast<float>(input[n].l) * kInputScale;
    float b = static_cast<float>(input[n].r) * kInputScale;
    input_energy += a * a + b * b;
    float dry_l = buffer_[n].l, dry_r = buffer_[n].r;
    float del_l = a * in_d, del_r = b * in_d;
    float cho_l = a * in_c, cho_r = b * in_c;
    float rev_l = a * in_r, rev_r = b * in_r;
    for (int k = 0; k < num_mixed; ++k) {
      float x = mixed[k][n].l;
      float y = mixed[k][n].r;
      dry_l += x;
      dry_r += y;
      del_l += x * gain_d[k];
      del_r += y * gain_d[k];
      cho_l += x * gain_c[k];
      cho_r += y * gain_c[k];
      rev_l += x * gain_r[k];
      rev_r += y * gain_r[k];
    }
    dry_l *= kLanesGain;
    dry_r *= kLanesGain;
    lanes_energy += (dry_l + dry_r) * (dry_l + dry_r);
    buffer_[n].l = dry_l + a;
    buffer_[n].r = dry_r + b;
    delay_bus_[n].l = del_l;
    delay_bus_[n].r = del_r;
    chorus_bus_[n].l = cho_l;
    chorus_bus_[n].r = cho_r;
    reverb_bus_[n].l = rev_l;
    reverb_bus_[n].r = rev_r;
  }
  input_energy *= inverse_size;
  float d_sum = 0.0f, dc_sum = 0.0f, dr_sum = 0.0f;
  float c_sum = 0.0f, cr_sum = 0.0f;
  for (int l = 0; l <= kNumLanes; ++l) {
    float energy = input_energy;
    float delay_energy = input_energy;
    if (l < kNumLanes) {
      float e = lane_[l].level() * kLanesGain;
      energy = e * e;
      delay_energy = energy * kLaneDelayDrive * kLaneDelayDrive;
    }
    delay_energy_[l] += (send_d[l] * delay_energy - delay_energy_[l]) * kDelayEnergyCoefficient;
    chorus_energy_[l] += (send_c[l] * energy - chorus_energy_[l]) * kChorusEnergyCoefficient;
    d_sum += delay_energy_[l];
    dc_sum += delay_energy_[l] * send_c[l];
    dr_sum += delay_energy_[l] * send_r[l];
    c_sum += chorus_energy_[l];
    cr_sum += chorus_energy_[l] * send_r[l];
  }
  // With nothing sent lately, a ringing tail keeps the routing it had.
  const float kSilent = 1e-12f;
  float echo_to_chorus_end = d_sum > kSilent ? dc_sum / d_sum : echo_to_chorus_;
  float echo_to_reverb_end = d_sum > kSilent ? dr_sum / d_sum : echo_to_reverb_;
  float chorus_to_reverb_end = c_sum > kSilent ? cr_sum / c_sum : chorus_to_reverb_;
  float e2c = echo_to_chorus_;
  float e2r = echo_to_reverb_;
  float c2r = chorus_to_reverb_;
  float e2c_step = (echo_to_chorus_end - e2c) * inverse_size;
  float e2r_step = (echo_to_reverb_end - e2r) * inverse_size;
  float c2r_step = (chorus_to_reverb_end - c2r) * inverse_size;
  echo_to_chorus_ = echo_to_chorus_end;
  echo_to_reverb_ = echo_to_reverb_end;
  chorus_to_reverb_ = chorus_to_reverb_end;

  // 2. Delay: Overcast's tape delay, fully wet, on the delay bus. The echoes
  // return at the DELAY page's BLEND (equal-power wet gain: the same echo
  // level as Overcast's mix knob), and go on into the chorus and reverb
  // buses as much as the lanes that made them do.
  DelayParams delay = p.delay;
  delay.freeze = p.freeze;
  delay.mix = 1.0f;
  delay_.Process(delay, delay_bus_, size);
  float unused, return_end;
  EqualPower(p.delay.mix, &unused, &return_end);
  float gain = delay_return_;
  float step = (return_end - gain) * inverse_size;
  delay_return_ = return_end;
  for (size_t n = 0; n < size; ++n) {
    gain += step;
    e2c += e2c_step;
    e2r += e2r_step;
    float a = delay_bus_[n].l * gain;
    float b = delay_bus_[n].r * gain;
    returns_[n].l = a;
    returns_[n].r = b;
    chorus_bus_[n].l += a * e2c;
    chorus_bus_[n].r += b * e2c;
    reverb_bus_[n].l += a * e2r;
    reverb_bus_[n].r += b * e2r;
  }

  // 3. Chorus: Overcast's chorus, fully wet, on the chorus bus; returns at
  // the CHORUS page's BLEND, and on into the reverb bus. Skipped (as Overcast
  // does) while its return is off.
  EqualPower(p.chorus.mix, &unused, &return_end);
  if (return_end > 0.0f || chorus_return_ > 0.0f) {
    ChorusParams chorus = p.chorus;
    chorus.mix = 1.0f;
    chorus_.Process(chorus, chorus_bus_, size);
    gain = chorus_return_;
    step = (return_end - gain) * inverse_size;
    for (size_t n = 0; n < size; ++n) {
      gain += step;
      c2r += c2r_step;
      float a = chorus_bus_[n].l * gain;
      float b = chorus_bus_[n].r * gain;
      returns_[n].l += a;
      returns_[n].r += b;
      reverb_bus_[n].l += a * c2r;
      reverb_bus_[n].r += b * c2r;
    }
  }
  chorus_return_ = return_end;

  // 4. Plate reverb, wet only, on the reverb bus; returns at the REVERB
  // page's BLEND, less while the lanes play over it.
  ReverbParams reverb = p.reverb;
  reverb.freeze = p.freeze;
  reverb_.Process(reverb, reverb_bus_, wet_, size);
  EqualPower(p.reverb_mix, &unused, &return_end);
  float lanes_rms = sqrtf(0.25f * lanes_energy * inverse_size);
  lanes_level_ += (lanes_rms - lanes_level_) *
      (lanes_rms > lanes_level_ ? kReverbDuckAttack : kReverbDuckRelease);
  float duck = lanes_level_ * (1.0f / kReverbDuckLevel);
  if (duck > 1.0f) duck = 1.0f;
  duck_ += (duck - duck_) * kReverbDuckSmooth;
  return_end *= 1.0f - kReverbDuck * duck_;
  gain = reverb_return_;
  step = (return_end - gain) * inverse_size;
  reverb_return_ = return_end;
  for (size_t n = 0; n < size; ++n) {
    gain += step;
    returns_[n].l += wet_[n].l * gain;
    returns_[n].r += wet_[n].r * gain;
  }

  // 5. Global dry/wet: the dry lanes, plus every return scaled by it. The
  // trim keeps the factory sound at beta 2's level (there, the chorus and
  // reverb crossfades took the dry lanes down to 0.768).
  const float kSendMixTrim = 0.768f;
  float global = global_mix_;
  float global_step = (p.global_mix - global_mix_) * inverse_size;
  global_mix_ = p.global_mix;
  // Outputs split (beta 18): the dry lanes and the audio input on the left,
  // the returns on the right, each summed to mono. Switching crossfades.
  float split = split_;
  if (split <= 0.0f && !p.split_outputs) {
    for (size_t n = 0; n < size; ++n) {
      global += global_step;
      buffer_[n].l = (buffer_[n].l + returns_[n].l * global) * kSendMixTrim;
      buffer_[n].r = (buffer_[n].r + returns_[n].r * global) * kSendMixTrim;
    }
  } else {
    float change = static_cast<float>(size) / (kSplitFadeTime * kSampleRate);
    float split_end = p.split_outputs ? split + change : split - change;
    CONSTRAIN(split_end, 0.0f, 1.0f);
    float split_step = (split_end - split) * inverse_size;
    for (size_t n = 0; n < size; ++n) {
      global += global_step;
      split += split_step;
      float wet_l = returns_[n].l * global;
      float wet_r = returns_[n].r * global;
      float dry = 0.5f * (buffer_[n].l + buffer_[n].r);
      float wet = kSplitWetSum * (wet_l + wet_r);
      float l = buffer_[n].l + wet_l;
      float r = buffer_[n].r + wet_r;
      buffer_[n].l = (l + (dry - l) * split) * kSendMixTrim;
      buffer_[n].r = (r + (wet - r) * split) * kSendMixTrim;
    }
    split_ = split_end;
  }

  // 6. Master: width (not across split outputs), volume, tape, DJ filter,
  // limiter.
  master_.Process(p.master, buffer_, size, split_);

  // 7. Mute ramp (flash writes), play / stop, level meter, output.
  float level = output_level * 32767.0f;
  float mute_target = mute_ ? 0.0f : 1.0f;
  const float kMuteStep = 1.0f / (mute_time_ * kSampleRate);
  // Play / stop: the ramp is applied squared, so the fade sounds even.
  float play_step = playing_ ? 1.0f / (kPlayFadeTime * kSampleRate)
                             : -1.0f / (kStopFadeTime * kSampleRate);
  bool was_audible = play_gain_ > 0.0f;
  float peak = peak_ * 0.995f;
  for (size_t n = 0; n < size; ++n) {
    if (mute_gain_ < mute_target) {
      mute_gain_ += kMuteStep;
      if (mute_gain_ > mute_target) mute_gain_ = mute_target;
    } else if (mute_gain_ > mute_target) {
      mute_gain_ -= kMuteStep;
      if (mute_gain_ < mute_target) mute_gain_ = mute_target;
    }
    play_gain_ += play_step;
    CONSTRAIN(play_gain_, 0.0f, 1.0f);
    float gain = mute_gain_ * play_gain_ * play_gain_;
    float l = buffer_[n].l * gain;
    float r = buffer_[n].r * gain;
    float a = fabsf(l) > fabsf(r) ? fabsf(l) : fabsf(r);
    if (a > peak) peak = a;
    output[n].l = static_cast<short>(l * level);
    output[n].r = static_cast<short>(r * level);
  }
  peak_ = peak;
  // Faded out: no old notes or echoes when it plays again.
  if (was_audible && play_gain_ <= 0.0f) reset_ = true;
}

}  // namespace rain
