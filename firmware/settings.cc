// Rain — flash persistence (MIT License).

#include "rain/settings.h"

#include <cstring>

#include "rain/presets.h"

#ifndef TEST
#include "stmlib/system/storage.h"
#endif

namespace rain {

void PresetSlots::Init(const Bank* stored, State* state) {
  DefaultState(state);
  if (stored && BankValid(*stored)) {
    if (stored != &bank_) bank_ = *stored;
  } else {
    InitBank(&bank_);
  }
  int n = bank_.active;
  state->preset = n;
  if (user(n)) {
    // A user save comes back as it was left, panel position included.
    if (!UnpackRecord(bank_.slot[n], state)) {
      DefaultState(state);
      FactoryPreset(n, state);
      state->preset = n;
    }
  } else {
    FactoryPreset(n, state);
  }
}

void PresetSlots::Load(int n, State* state) const {
  n &= 7;
  if (user(n)) {
    State saved;
    DefaultState(&saved);
    if (UnpackRecord(bank_.slot[n], &saved)) {
      CopySound(saved, state);
    } else {
      FactoryPreset(n, state);
    }
  } else {
    FactoryPreset(n, state);
  }
  state->preset = n;
  state->hold = false;
}

void PresetSlots::Save(int n, State* state) {
  n &= 7;
  PackRecord(*state, &bank_.slot[n]);
  bank_.user |= static_cast<uint8_t>(1 << n);
  bank_.active = static_cast<uint8_t>(n);
  state->preset = n;
}

void PresetSlots::Restore(int n, State* state) {
  n &= 7;
  memset(&bank_.slot[n], 0, sizeof(bank_.slot[n]));
  bank_.user &= static_cast<uint8_t>(~(1 << n));
  bank_.active = static_cast<uint8_t>(n);
  FactoryPreset(n, state);
  state->preset = n;
  state->hold = false;
}

#ifndef TEST

stmlib::Storage<1> stock_storage;     // 0x08004000, 16 KB, stock record
stmlib::Storage<11> rain_storage;     // 0x080E0000, 128 KB

void Settings::Init() {
  calibration_found_ = stock_storage.ParsimoniousLoad(&stock_, &stock_token_);
  if (!calibration_found_) {
    memset(&stock_, 0, sizeof(stock_));
    stock_.calibration.pitch_offset = 66.67f;   // stock Clouds defaults
    stock_.calibration.pitch_scale = -84.26f;
    for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) {
      stock_.calibration.offset[i] = 0.505f;
    }
  }
  // The bank is read straight into the slots' copy: no second 840-byte
  // buffer.
  Bank* stored = const_cast<Bank*>(&slots_.bank());
  state_found_ = rain_storage.ParsimoniousLoad(stored, &bank_token_) &&
      BankValid(*stored);
  if (!state_found_) {
    // Overcast's record, an older Rain record or nothing: the factory
    // presets, and the next save erases the sector instead of writing next
    // to foreign data.
    bank_token_ = 0;
  }
  slots_.Init(state_found_ ? stored : NULL, &state_);
}

void Settings::WriteBank() {
  rain_storage.ParsimoniousSave(slots_.bank(), &bank_token_);
}

void Settings::SavePreset(int n) {
  slots_.Save(n, &state_);
  WriteBank();
}

void Settings::LoadPreset(int n) {
  slots_.Load(n, &state_);
}

void Settings::RestorePreset(int n) {
  slots_.Restore(n, &state_);
  WriteBank();
}

void Settings::SaveCalibration() {
  stock_storage.ParsimoniousSave(stock_, &stock_token_);
  calibration_found_ = true;
}

#endif  // TEST

}  // namespace rain
