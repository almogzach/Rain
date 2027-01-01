// Rain — buttons and LEDs (MIT License). Pure logic, as Overcast's UiLogic.
//
//  LOAD tap             back to the lanes (orange), then next lane (as it is
//                       let go); while it is down, all four lights glow
//  LOAD held + knob     lane: rate, register, attack, release, sound
//                       generator: tempo, dynamics, gate, scatter, filter env
//                       delay, chorus, reverb pages: that effect's send of
//                       lanes 1-4, audio input
//                       master page: volume, width, DJ filter, tape (the
//                       knobs alone: volume of lanes 1-4)
//  MODE tap             lanes -> generator (red) -> FX pages 1-4 (green)
//                       -> generator ...
//  MODE hold 1.5 s      straight to the master page (FX page 4), from any screen
//  MODE + FREEZE held 1.5 s   PITCH in octaves on/off
//  MODE + LOAD          stop / play (at the second press); stopped, the
//                       lights breathe
//  FREEZE tap           hold the loop (locked whatever LOCK says) on/off
//  FREEZE hold 1 s      reverse delay on/off (on release)
//  FREEZE held + POSITION  browse the 8 presets (lights: green 1-4,
//                       orange 5-8); let go of FREEZE: load it (back on the
//                       preset you were on: nothing happens)
//  FREEZE + LOAD        save into the preset (the browsed one, or the
//                       current one), on release; held 3 s (red fill): that
//                       slot back to its factory preset
//  power-on + LOAD      V/OCT calibration (C1, then C3)
//  power-on + MODE      level meter for firmware updates: the lights show
//                       the audio at IN exactly as the update screen does
//                       (green, green, orange, red); LOAD: CPU load meter
//                       instead; MODE: play
//
// LEDs: orange screens show the lane (steady orange); each lane's LED
// flashes green on its notes. The red screen glows dim red, each LED
// flashing red on its lane's notes. Green screens: one green light per page;
// LOAD held on the delay page shows the delay sends (green = in the delay,
// brighter = more; dim red = out of it). The master page shows the lane volumes
// (green up to noon, orange above it, dim red = silent); LOAD held there:
// light 4, the others glowing.
// A stepped knob (scale, length, rate, register, sound, delay note, chorus
// mode, tempo ratio) shows its step for a moment: LED = step 1-4 of the
// group, green for 1-4, orange 5-8, red 9-12; step 13 (sound) = all four
// red. FREEZE LED: the loop is held,
// or the FREEZE jack holds the effects.

#ifndef RAIN_UI_H_
#define RAIN_UI_H_

#include "stmlib/stmlib.h"

#include "rain/controls.h"
#include "rain/state.h"

namespace rain {

enum UiMode {
  UI_MODE_SPLASH,
  UI_MODE_NORMAL,
  UI_MODE_CALIBRATION_1,
  UI_MODE_CALIBRATION_2,
  UI_MODE_CALIBRATION_DONE,
  UI_MODE_PANIC,
  UI_MODE_DIAGNOSTICS
};

enum SwitchId {
  SWITCH_MODE,
  SWITCH_LOAD,
  SWITCH_FREEZE,
  SWITCH_LAST
};

enum BootStatus {
  BOOT_OK,
  BOOT_DEFAULTS,
  BOOT_IMAGE_ERROR
};

enum UiRequest {
  UI_REQUEST_NONE,
  UI_REQUEST_SAVE_PRESET,      // request_slot(): save the sound there
  UI_REQUEST_LOAD_PRESET,      // request_slot(): load it
  UI_REQUEST_RESTORE_PRESET,   // request_slot(): back to factory, load it
  UI_REQUEST_SAVE_CALIBRATION
};

enum Feedback {
  FEEDBACK_NONE,
  FEEDBACK_TOGGLE,
  FEEDBACK_SAVE,
  FEEDBACK_PRESET              // the slot just loaded, for a moment
};

struct LedFrame {
  uint8_t red[4];
  uint8_t green[4];
  bool freeze;
};

const uint32_t kFreezeHold = 1000;
const uint32_t kLongHold = 1500;
// A button counts as let go once its debounced reading has been open this
// long (ms). The debouncer needs 8 closed readings to say "pressed" again, so
// a contact gap of g ms reads as open for g + 7: gaps under 30 ms are ignored.
const uint32_t kReleaseTime = 37;
const uint32_t kStepShowTime = 1200;
const uint32_t kSplashTime = 1100;
const uint32_t kImageErrorTime = 3000;
const uint32_t kNoteFlashTime = 70;
const float kShiftTravel = 0.02f;
const uint32_t kSlotShowDelay = 250;   // FREEZE held: the preset shows
const uint32_t kBreathTime = 2048;     // stopped: one breath of the lights
const uint32_t kPresetShowTime = 800;  // after a load
const uint32_t kRestoreFillStart = 1000;
const uint32_t kRestoreHold = 3000;    // FREEZE + LOAD: factory preset

class Ui {
 public:
  Ui() { }
  ~Ui() { }

  void Init(State* state, Controls* controls, uint8_t brightness,
            bool load_held_at_boot, bool mode_held_at_boot, BootStatus boot,
            uint32_t now);
  void Tick(uint32_t now, const bool* pressed);
  // note_at: per lane, the time (ms) of its last note.
  void Paint(uint32_t now, const uint32_t* note_at, float cpu_load,
             LedFrame* frame) const;

  inline UiRequest TakeRequest() {
    UiRequest r = request_;
    request_ = UI_REQUEST_NONE;
    return r;
  }
  inline int request_slot() const { return request_slot_; }
  // MODE + LOAD was pressed: stop or play (taken in the SysTick itself: the
  // main loop may be busy with a preset or a save).
  inline bool TakePlayToggle() {
    bool toggle = play_toggle_;
    play_toggle_ = false;
    return toggle;
  }
  inline void set_playing(bool playing) { playing_ = playing; }
  // The input level (clouds::Meter, as the bootloader measures it).
  inline void set_input_peak(int32_t peak) { input_peak_ = peak; }
  inline UiMode mode() const { return mode_; }
  inline void Panic(uint32_t now) {
    mode_ = UI_MODE_PANIC;
    mode_until_ = now + 2000;
  }

 private:
  void OnPress(int i, uint32_t now);
  void OnLongPress(int i, uint32_t now);
  void OnTap(int i, uint32_t now);
  void OnFreezeRelease(uint32_t now);
  void UpdateCombo(uint32_t now, const bool* pressed);
  void PaintLoadHeld(LedFrame* frame, int group) const;
  bool Browsed() const;
  int TargetSlot() const;
  void Request(UiRequest r, int slot);
  bool PaintStep(uint32_t now, LedFrame* frame) const;
  static void PaintInputMeter(int32_t peak, LedFrame* frame);

  State* state_;
  Controls* controls_;
  uint8_t brightness_;
  UiMode mode_;
  uint32_t mode_until_;
  uint32_t boot_time_;
  BootStatus boot_;
  // Written by the 1 kHz SysTick, read by the main loop: volatile, or the
  // compiler reads them once and the main loop never sees a request (beta
  // 1-4: saves and preset loads never happened on the module).
  volatile UiRequest request_;
  volatile int request_slot_;
  int32_t input_peak_;
  bool play_toggle_;
  bool playing_;
  bool meter_cpu_;           // power-on + MODE: CPU load instead of input

  // FREEZE + LOAD: save (on release) or factory restore (held 3 s).
  bool combo_;
  bool combo_fired_;
  uint32_t combo_at_;

  bool held_[SWITCH_LAST];           // pressed, short contact gaps bridged
  uint32_t open_ticks_[SWITCH_LAST];
  bool was_pressed_[SWITCH_LAST];
  bool consumed_[SWITCH_LAST];
  bool long_fired_[SWITCH_LAST];
  uint32_t press_time_[SWITCH_LAST];
  float knob_travel_at_press_[SWITCH_LAST];

  Feedback feedback_;
  bool feedback_on_;
  uint32_t feedback_at_;
  int feedback_slot_;

  DISALLOW_COPY_AND_ASSIGN(Ui);
};

}  // namespace rain

#endif  // RAIN_UI_H_
