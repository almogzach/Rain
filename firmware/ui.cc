// Rain — buttons and LEDs (MIT License).

#include "rain/ui.h"

#include <cstring>

namespace rain {

void Ui::Init(State* state, Controls* controls, uint8_t brightness,
              bool load_held_at_boot, bool mode_held_at_boot,
              BootStatus boot, uint32_t now) {
  state_ = state;
  controls_ = controls;
  brightness_ = brightness;
  request_ = UI_REQUEST_NONE;
  request_slot_ = 0;
  input_peak_ = 0;
  play_toggle_ = false;
  playing_ = true;
  meter_cpu_ = false;
  combo_ = false;
  combo_fired_ = false;
  combo_at_ = 0;
  feedback_slot_ = 0;
  state_->freeze_held = false;
  for (int i = 0; i < SWITCH_LAST; ++i) {
    was_pressed_[i] = false;
    consumed_[i] = false;
    long_fired_[i] = false;
    press_time_[i] = now;
    knob_travel_at_press_[i] = 0.0f;
  }
  for (int i = 0; i < SWITCH_LAST; ++i) {
    held_[i] = false;
    open_ticks_[i] = 0;
  }
  // Held through power-on: the debouncer starts out open, which must not
  // count as letting go (that ended the level meter at once).
  held_[SWITCH_LOAD] = load_held_at_boot;
  held_[SWITCH_MODE] = mode_held_at_boot && !load_held_at_boot;
  feedback_ = FEEDBACK_NONE;
  feedback_on_ = false;
  feedback_at_ = 0;
  if (load_held_at_boot) {
    mode_ = UI_MODE_CALIBRATION_1;
    was_pressed_[SWITCH_LOAD] = true;
    consumed_[SWITCH_LOAD] = true;
  } else if (mode_held_at_boot) {
    mode_ = UI_MODE_DIAGNOSTICS;
    was_pressed_[SWITCH_MODE] = true;
    consumed_[SWITCH_MODE] = true;
  } else {
    mode_ = UI_MODE_SPLASH;
  }
  boot_ = boot;
  boot_time_ = now;
  mode_until_ = now + (boot == BOOT_IMAGE_ERROR ? kImageErrorTime : kSplashTime);
}

void Ui::Tick(uint32_t now, const bool* debounced) {
  // A worn or dirty contact can open for some ms under a steady finger: a
  // button is only let go once it has stayed open for kReleaseTime.
  for (int i = 0; i < SWITCH_LAST; ++i) {
    if (debounced[i]) {
      held_[i] = true;
      open_ticks_[i] = 0;
    } else if (held_[i] && ++open_ticks_[i] >= kReleaseTime) {
      held_[i] = false;
    }
  }
  const bool* pressed = held_;
  if ((mode_ == UI_MODE_SPLASH || mode_ == UI_MODE_CALIBRATION_DONE ||
       mode_ == UI_MODE_PANIC) && static_cast<int32_t>(now - mode_until_) >= 0) {
    mode_ = UI_MODE_NORMAL;
  }
  float travel = controls_->knob_travel();
  for (int i = 0; i < SWITCH_LAST; ++i) {
    if (pressed[i] && !was_pressed_[i]) {
      press_time_[i] = now;
      knob_travel_at_press_[i] = travel;
      consumed_[i] = false;
      long_fired_[i] = false;
      was_pressed_[i] = true;
      OnPress(i, now);
    } else if (pressed[i] && !consumed_[i] && !long_fired_[i]) {
      // FREEZE acts on release (tap, 1 s hold, or a browse), see below.
      if (i == SWITCH_FREEZE) continue;
      uint32_t since = press_time_[i];
      if (i == SWITCH_MODE && was_pressed_[SWITCH_FREEZE] &&
          static_cast<int32_t>(press_time_[SWITCH_FREEZE] - since) > 0) {
        since = press_time_[SWITCH_FREEZE];  // MODE + FREEZE: from the second
      }
      if (i == SWITCH_LOAD && travel - knob_travel_at_press_[i] > kShiftTravel) {
        consumed_[i] = true;  // a knob was turned: LOAD layer use
      } else if (now - since >= kLongHold) {
        // MODE has no knob layer: a hold counts even while a knob (or CV at
        // POSITION or DENSITY, summed with it) moves.
        long_fired_[i] = true;
        OnLongPress(i, now);
      }
    } else if (!pressed[i] && was_pressed_[i]) {
      was_pressed_[i] = false;
      if (i == SWITCH_FREEZE) {
        OnFreezeRelease(now);
        continue;
      }
      if (travel - knob_travel_at_press_[i] > kShiftTravel) {
        consumed_[i] = true;
      }
      if (!consumed_[i] && !long_fired_[i]) {
        OnTap(i, now);
      }
    }
  }
  UpdateCombo(now, pressed);
  bool normal = mode_ == UI_MODE_NORMAL;
  state_->load_held = normal && pressed[SWITCH_LOAD] && was_pressed_[SWITCH_LOAD];
}

void Ui::OnPress(int i, uint32_t now) {
  if (mode_ != UI_MODE_NORMAL) return;
  if (i == SWITCH_FREEZE) {
    // POSITION browses the presets while FREEZE is down (Controls).
    state_->freeze_held = true;
  }
  bool combo = (i == SWITCH_FREEZE && was_pressed_[SWITCH_LOAD]) ||
      (i == SWITCH_LOAD && was_pressed_[SWITCH_FREEZE]);
  if (combo && !combo_) {
    consumed_[SWITCH_FREEZE] = consumed_[SWITCH_LOAD] = true;
    combo_ = true;
    combo_fired_ = false;
    combo_at_ = now;
  }
  bool play = !was_pressed_[SWITCH_FREEZE] && !combo_ &&
      ((i == SWITCH_MODE && was_pressed_[SWITCH_LOAD]) ||
       (i == SWITCH_LOAD && was_pressed_[SWITCH_MODE]));
  if (play) {
    // No screen or lane change, and no master page, from these presses.
    consumed_[SWITCH_MODE] = consumed_[SWITCH_LOAD] = true;
    play_toggle_ = true;
    feedback_ = FEEDBACK_TOGGLE;
    feedback_on_ = !playing_;
    feedback_at_ = now;
  }
}

bool Ui::Browsed() const {
  return state_->freeze_held && controls_->browse_travel() > kShiftTravel;
}

int Ui::TargetSlot() const {
  return Browsed() ? controls_->browse_slot() : (state_->preset & 7);
}

void Ui::Request(UiRequest r, int slot) {
  request_ = r;
  request_slot_ = slot & 7;
}

void Ui::UpdateCombo(uint32_t now, const bool* pressed) {
  if (!combo_) return;
  bool both = pressed[SWITCH_FREEZE] && pressed[SWITCH_LOAD];
  if (!combo_fired_) {
    if (both && now - combo_at_ >= kRestoreHold) {
      combo_fired_ = true;
      int slot = TargetSlot();
      Request(UI_REQUEST_RESTORE_PRESET, slot);
      feedback_ = FEEDBACK_PRESET;
      feedback_slot_ = slot;
      feedback_at_ = now;
    } else if (!both) {
      // Either button let go first: save.
      combo_fired_ = true;
      Request(UI_REQUEST_SAVE_PRESET, TargetSlot());
      feedback_ = FEEDBACK_SAVE;
      feedback_at_ = now;
    }
  }
  if (!pressed[SWITCH_FREEZE] && !pressed[SWITCH_LOAD]) {
    combo_ = false;
  }
}

void Ui::OnFreezeRelease(uint32_t now) {
  bool browsed = Browsed();
  int slot = controls_->browse_slot();
  if (combo_ && !combo_fired_) {
    // The combo saves first (UpdateCombo, with FREEZE still counted).
    combo_fired_ = true;
    Request(UI_REQUEST_SAVE_PRESET, browsed ? slot : (state_->preset & 7));
    feedback_ = FEEDBACK_SAVE;
    feedback_at_ = now;
  }
  state_->freeze_held = false;
  if (mode_ != UI_MODE_NORMAL || consumed_[SWITCH_FREEZE]) return;
  if (browsed) {
    if (slot != (state_->preset & 7)) {
      Request(UI_REQUEST_LOAD_PRESET, slot);
      feedback_ = FEEDBACK_PRESET;
      feedback_slot_ = slot;
      feedback_at_ = now;
    }
    // Back on the preset it started from: nothing (a cancel).
  } else if (now - press_time_[SWITCH_FREEZE] >= kFreezeHold) {
    state_->reverse = !state_->reverse;
    feedback_ = FEEDBACK_TOGGLE;
    feedback_on_ = state_->reverse;
    feedback_at_ = now;
  } else {
    state_->hold = !state_->hold;
  }
}

void Ui::OnLongPress(int i, uint32_t now) {
  if (mode_ != UI_MODE_NORMAL) return;
  switch (i) {
    case SWITCH_MODE:
      if (combo_) break;  // FREEZE + LOAD is busy saving
      if (!was_pressed_[SWITCH_FREEZE]) {
        // Straight to the master page, from any screen.
        state_->fx_page = kNumFxPages - 1;
        state_->screen = SCREEN_FX;
        break;
      }
      if (Browsed()) break;  // FREEZE is picking a preset
      consumed_[SWITCH_FREEZE] = true;  // no loop hold or reverse on release
      state_->freeze_held = false;
      state_->octave_lock = !state_->octave_lock;
      feedback_ = FEEDBACK_TOGGLE;
      feedback_on_ = state_->octave_lock;
      feedback_at_ = now;
      break;
    default:
      break;
  }
}

void Ui::OnTap(int i, uint32_t now) {
  switch (mode_) {
    case UI_MODE_NORMAL:
      switch (i) {
        case SWITCH_MODE:
          if (state_->screen == SCREEN_LANES) {
            state_->screen = SCREEN_GENERATOR;
          } else if (state_->screen == SCREEN_GENERATOR) {
            state_->screen = SCREEN_FX;
            state_->fx_page = 0;
          } else if (state_->fx_page < kNumFxPages - 1) {
            ++state_->fx_page;
          } else {
            state_->screen = SCREEN_GENERATOR;
          }
          break;
        case SWITCH_LOAD:
          if (state_->screen != SCREEN_LANES) {
            state_->screen = SCREEN_LANES;
          } else {
            state_->lane_index = (state_->lane_index + 1) % kNumLanes;
          }
          break;
      }
      break;
    case UI_MODE_CALIBRATION_1:
      if (i == SWITCH_LOAD) {
        controls_->CalibrateC1();
        mode_ = UI_MODE_CALIBRATION_2;
      }
      break;
    case UI_MODE_CALIBRATION_2:
      if (i == SWITCH_LOAD) {
        if (controls_->CalibrateC3()) {
          request_ = UI_REQUEST_SAVE_CALIBRATION;
          mode_ = UI_MODE_CALIBRATION_DONE;
          mode_until_ = now + 1000;
        } else {
          Panic(now);
        }
      }
      break;
    case UI_MODE_DIAGNOSTICS:
      if (i == SWITCH_MODE) mode_ = UI_MODE_NORMAL;
      if (i == SWITCH_LOAD) meter_cpu_ = !meter_cpu_;
      break;
    default:
      break;
  }
}

static inline void SetColor(LedFrame* f, int led, int group, uint8_t level) {
  // group 0 = green, 1 = orange, 2 = red
  f->red[led] = group == 0 ? 0 : level;
  f->green[led] = group == 2 ? 0 : level;
}

// A stepped knob just moved: its step, for a moment.
bool Ui::PaintStep(uint32_t now, LedFrame* frame) const {
  int param = controls_->last_stepped_param();
  uint32_t c_now = controls_->now();
  if (param < 0 || c_now - controls_->last_stepped_at() > kStepShowTime) {
    return false;
  }
  // Only while the knob's layer is on screen.
  bool on_screen = false;
  for (int k = 0; k < kNumKnobs; ++k) {
    on_screen = on_screen || LayerParam(controls_->layer(), k) == param;
  }
  if (!on_screen) return false;
  int index = controls_->StepIndex(param);
  if (index < 0) return false;
  if (param == kGlobalBase + G_SCALE && index >= kNumPlainScales) {
    // The progressions: one green light among red ones.
    for (int i = 0; i < 4; ++i) {
      SetColor(frame, i, i == index - kNumPlainScales ? 0 : 2, brightness_);
    }
  } else if (index >= 12) {
    // Step 13 (the last sound): all four lights red.
    for (int i = 0; i < 4; ++i) SetColor(frame, i, 2, brightness_);
  } else {
    SetColor(frame, index & 3, index >> 2, brightness_);
  }
  (void)now;
  return true;
}

// The bootloader's level bar (clouds/bootloader/bootloader.cc: lut_db and
// Leds::PaintBar), so the lights read the same here as on the update screen:
// light 1 fills from -24 to -18 dBFS of meter level, light 2 (green) to -12,
// light 3 (orange) to -6, light 4 (red) to 0.
void Ui::PaintInputMeter(int32_t peak, LedFrame* frame) {
  int32_t index = peak >> 7;
  if (index > 255) index = 255;
  if (index < 16) return;
  int32_t db = static_cast<int32_t>(
      8192.0f * poly4::FastLog2(static_cast<float>(index) / 16.0f));
  if (db > 32767) db = 32767;
  db <<= 1;
  if (db >= 49152) {
    SetColor(frame, 3, 2, static_cast<uint8_t>((db - 49152) >> 6));
    SetColor(frame, 2, 1, 255);
    SetColor(frame, 1, 0, 255);
    SetColor(frame, 0, 0, 255);
  } else if (db >= 32768) {
    SetColor(frame, 2, 1, static_cast<uint8_t>((db - 32768) >> 6));
    SetColor(frame, 1, 0, 255);
    SetColor(frame, 0, 0, 255);
  } else if (db >= 16384) {
    SetColor(frame, 1, 0, static_cast<uint8_t>((db - 16384) >> 6));
    SetColor(frame, 0, 0, 255);
  } else {
    SetColor(frame, 0, 0, static_cast<uint8_t>(db >> 6));
  }
}

// LOAD is down: the lights that are off glow in the screen's color, from the
// press until it is let go.
void Ui::PaintLoadHeld(LedFrame* frame, int group) const {
  if (!state_->load_held) return;
  for (int i = 0; i < 4; ++i) {
    if (frame->red[i] == 0 && frame->green[i] == 0) {
      SetColor(frame, i, group, brightness_ / 3);
    }
  }
}

void Ui::Paint(uint32_t now, const uint32_t* note_at, float cpu_load,
               LedFrame* frame) const {
  memset(frame, 0, sizeof(*frame));
  uint8_t normal = brightness_;
  bool blink = (now & 127) < 64;

  switch (mode_) {
    case UI_MODE_SPLASH:
      {
        uint32_t t = now - boot_time_;
        frame->freeze = true;
        if (boot_ == BOOT_IMAGE_ERROR) {
          bool on = (t / 125) % 2 == 0;
          for (int i = 0; i < 4; ++i) SetColor(frame, i, 2, on ? 255 : 0);
        } else if (t < 600) {
          // Red rain falls: a red fill, one LED every 150 ms (Overcast's
          // fill is green).
          int lit = static_cast<int>(t / 150);
          for (int i = 0; i <= lit && i < 4; ++i) SetColor(frame, i, 2, 255);
        } else {
          bool on = t < 800 || (t >= 900 && t < 1100);
          int group = boot_ == BOOT_OK ? 0 : 1;
          for (int i = 0; i < 4; ++i) SetColor(frame, i, group, on ? 255 : 0);
        }
      }
      return;
    case UI_MODE_CALIBRATION_1:
      SetColor(frame, 0, 1, blink ? normal : 0);
      SetColor(frame, 1, 1, blink ? normal : 0);
      return;
    case UI_MODE_CALIBRATION_2:
      for (int i = 0; i < 4; ++i) SetColor(frame, i, 1, blink ? normal : 0);
      return;
    case UI_MODE_CALIBRATION_DONE:
      for (int i = 0; i < 4; ++i) SetColor(frame, i, 0, 255);
      return;
    case UI_MODE_PANIC:
      for (int i = 0; i < 4; ++i) SetColor(frame, i, 2, 255);
      return;
    case UI_MODE_DIAGNOSTICS:
      if (!meter_cpu_) {
        PaintInputMeter(input_peak_, frame);
        frame->freeze = (now & 128) != 0;   // as the update screen, waiting
        return;
      }
      {
        int group = cpu_load < 0.5f ? 0 : (cpu_load < 0.75f ? 1 : 2);
        for (int i = 0; i < 4; ++i) {
          float level = (cpu_load - 0.25f * static_cast<float>(i)) * 4.0f;
          CONSTRAIN(level, 0.0f, 1.0f);
          SetColor(frame, i, group, static_cast<uint8_t>(level * 255.0f));
        }
        frame->freeze = blink;
      }
      return;
    default:
      break;
  }

  frame->freeze = state_->hold || state_->freeze;

  if (feedback_ == FEEDBACK_SAVE && now - feedback_at_ < 1000) {
    bool on = ((now - feedback_at_) / 125) % 2 == 0;
    for (int i = 0; i < 4; ++i) SetColor(frame, i, 1, on ? 255 : 0);
    return;
  }
  if (feedback_ == FEEDBACK_TOGGLE && now - feedback_at_ < 800) {
    bool on = ((now - feedback_at_) / 200) % 2 == 0;
    for (int i = 0; i < 4; ++i) SetColor(frame, i, feedback_on_ ? 0 : 2, on ? 255 : 0);
    return;
  }
  if (combo_ && !combo_fired_) {
    // FREEZE + LOAD held: the slot it will save into, then (after 1 s) a
    // red fill towards the factory restore at 3 s.
    uint32_t t = now - combo_at_;
    if (t < kRestoreFillStart) {
      int slot = TargetSlot();
      SetColor(frame, slot & 3, (slot >> 2) & 1, normal);
    } else {
      float x = static_cast<float>(t - kRestoreFillStart) /
          static_cast<float>(kRestoreHold - kRestoreFillStart) * 4.0f;
      for (int i = 0; i < 4; ++i) {
        float level = x - static_cast<float>(i);
        CONSTRAIN(level, 0.0f, 1.0f);
        SetColor(frame, i, 2, static_cast<uint8_t>(level * 255.0f));
      }
    }
    return;
  }
  if (feedback_ == FEEDBACK_PRESET && now - feedback_at_ < kPresetShowTime) {
    SetColor(frame, feedback_slot_ & 3, (feedback_slot_ >> 2) & 1, 255);
    return;
  }
  if (state_->freeze_held && !combo_ &&
      (Browsed() || now - press_time_[SWITCH_FREEZE] >= kSlotShowDelay)) {
    // FREEZE held: the preset (green 1-4, orange 5-8), the browsed one as
    // POSITION turns.
    int slot = Browsed() ? controls_->browse_slot() : (state_->preset & 7);
    SetColor(frame, slot & 3, (slot >> 2) & 1, normal);
    return;
  }
  if (PaintStep(now, frame)) return;

  if (!playing_ && !state_->load_held) {
    // Stopped: the screen's lights breathe, between 1/8 and full.
    uint32_t t = now % kBreathTime;
    uint32_t up = t < kBreathTime / 2 ? t : kBreathTime - t;
    normal = static_cast<uint8_t>(
        normal / 8 + (normal - normal / 8) * up / (kBreathTime / 2));
  }

  switch (state_->screen) {
    case SCREEN_FX:
      if (state_->load_held && (state_->fx_page & 3) < 3) {
        // Sends of this page's effect (delay, chorus, reverb): each lane's
        // light, as bright as its send (dim red when the lane stays out).
        static const int kSendBase[3] = {
          G_DELAY_SEND_1, G_CHORUS_SEND_1, G_REVERB_SEND_1 };
        int base = kSendBase[state_->fx_page & 3];
        for (int l = 0; l < kNumLanes; ++l) {
          float send = state_->global[base + l];
          if (send > 0.02f) {
            SetColor(frame, l, 0, static_cast<uint8_t>(
                static_cast<float>(normal) * (0.15f + 0.85f * send)));
          } else {
            SetColor(frame, l, 2, normal / 6);
          }
        }
        return;
      }
      if (!state_->load_held && (state_->fx_page & 3) == 3) {
        // Master page: its knobs are the lane volumes. Green up to noon (as it is), orange
        // above it, brighter = louder; dim red when the lane is silent.
        for (int l = 0; l < kNumLanes; ++l) {
          float volume = LaneVolume(state_->global[G_LANE_VOLUME_1 + l]);
          if (volume > 0.01f) {
            SetColor(frame, l, volume > kLaneVolumeNoon ? 1 : 0,
                     static_cast<uint8_t>(static_cast<float>(normal) *
                                          (0.15f + 0.85f * volume)));
          } else {
            SetColor(frame, l, 2, normal / 6);
          }
        }
        return;
      }
      SetColor(frame, state_->fx_page & 3, 0, normal);
      if (state_->load_held && OutputsSplit(state_->global[G_OUTPUTS])) {
        // Master page + LOAD, outputs split: lights 1 and 2 orange (OUT L
        // and OUT R carry different things). Stereo: they glow green.
        SetColor(frame, 0, 1, normal);
        SetColor(frame, 1, 1, normal);
      }
      PaintLoadHeld(frame, 0);   // master page + LOAD: the master's settings
      return;
    case SCREEN_GENERATOR:
      for (int l = 0; l < kNumLanes; ++l) {
        bool flash = now - note_at[l] < kNoteFlashTime;
        SetColor(frame, l, 2, flash ? normal :
                 (state_->load_held ? normal / 2 : normal / 6));
      }
      return;
    default:
      {
        int current = state_->lane_index & 3;
        for (int l = 0; l < kNumLanes; ++l) {
          bool flash = now - note_at[l] < kNoteFlashTime;
          if (flash) {
            SetColor(frame, l, 0, normal);
          } else if (l == current) {
            SetColor(frame, l, 1, normal);
          }
        }
      }
      PaintLoadHeld(frame, 1);
      return;
  }
}

}  // namespace rain
