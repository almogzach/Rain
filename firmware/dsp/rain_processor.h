// Rain — complete signal chain (MIT License).
//
// four lanes + external audio in -> delay (a send: each lane chooses how
// much goes in; the echoes return on the DELAY page's BLEND) -> chorus ->
// plate reverb (equal-power mix) -> global dry/wet against the dry lanes ->
// master (width, volume, tape, DJ filter, limiter) -> codec. The effects and
// the master are Overcast's (poly4/dsp), unchanged; this file follows
// poly4/dsp/processor.cc with the lanes in place of the chord synth.

#ifndef RAIN_DSP_RAIN_PROCESSOR_H_
#define RAIN_DSP_RAIN_PROCESSOR_H_

#include "stmlib/stmlib.h"

#include "rain/dsp/rain_chorus.h"
#include "poly4/dsp/plate_reverb.h"
#include "poly4/dsp/tape_delay.h"
#include "rain/dsp/lane.h"
#include "rain/dsp/rain_master.h"
#include "rain/generator.h"

namespace rain {

struct ShortFrame {
  short l;
  short r;
};

struct ProcessorParams {
  LaneSoundParams lane[kNumLanes];
  // How much of each lane, and of the audio input, goes into each effect.
  float delay_send[kNumLanes];
  float delay_send_input;
  float chorus_send[kNumLanes];
  float chorus_send_input;
  float reverb_send[kNumLanes];
  float reverb_send_input;
  poly4::ChorusParams chorus;  // .mix: the chorus return level
  poly4::DelayParams delay;    // .mix: the echo return level
  poly4::ReverbParams reverb;
  float reverb_mix;            // the reverb return level
  float global_mix;
  bool split_outputs;          // dry on OUT L, effects on OUT R, each mono
  MasterParams master;
  bool freeze;
};

// Lanes level before external audio is summed in (as Overcast's kSynthGain).
const float kLanesGain = 0.5f;
// The lanes go into the delay this much louder (+6 dB): the echoes come back
// louder at every send and BLEND, and the self-oscillation, which the delay's
// own limiter sets, does not. The audio input's send stays at unity.
const float kLaneDelayDrive = 2.0f;
// The reverb steps back under the lanes' notes and comes back in the pauses:
// its return is multiplied by 1 - kReverbDuck (-8 dB) while the dry lanes are
// at kReverbDuckLevel (rms) or louder, less below. The audio input does not
// duck it.
const float kReverbDuck = 0.6f;
const float kReverbDuckLevel = 0.05f;
const float kReverbDuckAttack = 0.2f;     // per block: about 5 ms
const float kReverbDuckRelease = 0.005f;  // per block: about 200 ms
const float kReverbDuckSmooth = 0.05f;    // per block: about 20 ms
// The effects out, summed to mono, is this much of each side: 0.8 instead of
// 0.5 because echoes, chorus and reverb differ left and right and partly
// cancel (about 4 dB, measured over the presets). So dry and effects keep
// their stereo balance when both outs are mixed at the same level.
const float kSplitWetSum = 0.8f;
const float kSplitFadeTime = 0.02f;  // s, between stereo and split outputs
const size_t kLaneBufferSize = 512;  // floats per lane (= kEnsembleBufferSize)
// CPU governor: above this load (measured on the module, per block) the
// quietest sounding lane fades out (4 ms), at most every kShedCooldown blocks.
const float kShedLoad = 0.85f;
const int32_t kShedCooldown = 6;
const float kStopFadeTime = 2.0f;    // s, stop: to silence
const float kPlayFadeTime = 0.004f;  // s, play again

class Processor {
 public:
  Processor() { }
  ~Processor() { }

  // lane_buffers: kNumLanes x kLaneBufferSize floats.
  void Init(uint8_t* delay_buffer, size_t delay_buffer_size,
            int16_t* reverb_buffer, int16_t* predelay_buffer,
            float* chorus_buffer, float* lane_buffers);

  void NoteOn(int lane, const NoteEvent& e) { lane_[lane].NoteOn(e); }

  void Process(const ProcessorParams& p, const ShortFrame* input,
               ShortFrame* output, size_t size, float output_level);

  inline void set_mute(bool mute) { mute_ = mute; }
  // Mute ramp: 4 ms normally; a preset change fades out over longer.
  inline void set_mute_time(float seconds) { mute_time_ = seconds; }
  // Play / stop: stopping fades the output (lanes, effects and the audio
  // input) to silence over kStopFadeTime, then empties the lanes and the
  // effects, so playing starts clean. Apart from the mute, which a preset
  // change or a save uses and releases while stopped too. Called by the audio
  // interrupt, before each Process().
  inline void set_playing(bool playing) { playing_ = playing; }
  // Power-on: silent from the first block (after Init, which plays).
  inline void StartStopped() { playing_ = false; play_gain_ = 0.0f; }
  // At the next block: every lane silent, the delay, chorus and reverb
  // emptied (a preset starts clean). Safe from the main loop while muted.
  inline void RequestReset() { reset_ = true; }
  inline bool reset_pending() const { return reset_; }
  // CPU load of the last block (0..1), from the cycle counter.
  inline void set_load(float load) { load_ = load; }
  inline uint32_t shed_count() const { return shed_count_; }
  inline float peak() const { return peak_; }
  // How far the notes are pushing the reverb down: 0 (not) to 1 (fully).
  inline float reverb_duck() const { return duck_; }
  inline float max_delay() const { return delay_.max_delay(); }
  inline const Lane& lane(int l) const { return lane_[l]; }

 private:
  Lane lane_[kNumLanes];
  poly4::Chorus chorus_;
  poly4::TapeDelay delay_;
  poly4::PlateReverb reverb_;
  Master master_;
  void Reset();

  // Set by the main loop, read by the audio interrupt.
  volatile bool mute_;
  float mute_gain_;
  volatile float mute_time_;
  volatile bool reset_;
  bool playing_;
  float play_gain_;      // 1 = playing, 0 = stopped
  uint8_t* delay_buffer_;
  size_t delay_buffer_size_;
  int16_t* reverb_buffer_;
  int16_t* predelay_buffer_;
  float* chorus_buffer_;
  float* lane_buffers_;
  float load_;
  int32_t shed_cooldown_;
  uint32_t shed_count_;
  float global_mix_;
  float split_;          // 0 = stereo, 1 = split, between while it switches
  float peak_;

  // Effects as sends: each has its bus (what the lanes send) and a return
  // gain (its BLEND, equal-power wet curve), ramped across the block.
  StereoFrame buffer_[kBlockSize];   // dry lanes + input, then the mix
  StereoFrame lane_out_[kNumLanes][kBlockSize];  // lanes that send
  StereoFrame delay_bus_[kBlockSize];
  StereoFrame chorus_bus_[kBlockSize];
  StereoFrame reverb_bus_[kBlockSize];
  StereoFrame wet_[kBlockSize];
  StereoFrame returns_[kBlockSize];  // echoes + chorus + reverb
  float delay_return_;
  float chorus_return_;
  float reverb_return_;
  float lanes_level_;    // rms of the dry lanes, fast up, slow down
  float duck_;
  // Echoes (and the chorus) go on into the later effects as much as the
  // lanes that made them send there: an average of those sends, weighted by
  // how much each lane (and the input) has put into the delay lately (about
  // 0.5 s) or into the chorus (about 20 ms). Ramped across the block.
  float delay_energy_[kNumLanes + 1];
  float chorus_energy_[kNumLanes + 1];
  float echo_to_chorus_;
  float echo_to_reverb_;
  float chorus_to_reverb_;

  DISALLOW_COPY_AND_ASSIGN(Processor);
};

}  // namespace rain

#endif  // RAIN_DSP_RAIN_PROCESSOR_H_
