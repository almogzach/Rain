// Rain — flash persistence (MIT License). Hardware only.
//
// Sector 1: the stock Clouds settings record (calibration), shared with the
// stock firmware, Parasites and Overcast; only calibration writes it.
// Sector 11: Rain's eight preset slots (a Bank, its own magic). Overcast's
// record and Rain's beta 1-3 record are not read; the first save erases
// them.

#ifndef RAIN_SETTINGS_H_
#define RAIN_SETTINGS_H_

#include "stmlib/stmlib.h"

#include "rain/controls.h"
#include "rain/state.h"

namespace rain {

struct StockSettingsData {
  CalibrationData calibration;
  uint8_t stock_state[8];
  uint8_t padding[8];
};
static_assert(sizeof(StockSettingsData) == 64, "must match stock Clouds");

// The slots, without flash: loads and saves into a Bank in RAM. Settings
// adds the flash; the host tests use this alone.
class PresetSlots {
 public:
  PresetSlots() { }
  ~PresetSlots() { }

  // From a bank read from flash (NULL or invalid: all factory, slot 1).
  // Fills *state with the active slot, panel position included.
  void Init(const Bank* stored, State* state);

  // The sound of slot n into *state (the panel stays where it is). The
  // loop hold is released.
  void Load(int n, State* state) const;
  // *state's sound into slot n, which becomes the active one.
  void Save(int n, State* state);
  // Slot n back to its factory preset, loaded into *state, active.
  void Restore(int n, State* state);

  inline bool user(int n) const { return (bank_.user >> (n & 7)) & 1; }
  inline int active() const { return bank_.active; }
  inline const Bank& bank() const { return bank_; }

 private:
  Bank bank_;

  DISALLOW_COPY_AND_ASSIGN(PresetSlots);
};

class Settings {
 public:
  Settings() { }
  ~Settings() { }

  void Init();
  void SaveCalibration();
  void SavePreset(int n);
  void LoadPreset(int n);
  void RestorePreset(int n);

  inline CalibrationData* mutable_calibration() { return &stock_.calibration; }
  inline State* mutable_state() { return &state_; }
  inline bool calibration_found() const { return calibration_found_; }
  inline bool state_found() const { return state_found_; }

 private:
  void WriteBank();

  StockSettingsData stock_;
  uint16_t stock_token_;
  uint16_t bank_token_;
  PresetSlots slots_;
  State state_;
  bool calibration_found_;
  bool state_found_;

  DISALLOW_COPY_AND_ASSIGN(Settings);
};

}  // namespace rain

#endif  // RAIN_SETTINGS_H_
