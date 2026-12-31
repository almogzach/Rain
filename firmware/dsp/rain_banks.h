// Rain — its own DX7 voice banks (MIT License): sounds 10 to 13, next to
// Overcast's five built-in banks (sounds 5 to 9).

#ifndef RAIN_DSP_RAIN_BANKS_H_
#define RAIN_DSP_RAIN_BANKS_H_

#include "stmlib/stmlib.h"

#include "poly4/dsp/dx/dx_banks.h"

namespace rain {

const int kNumRainBanks = 4;
const int kNumLaneBanks = poly4::kNumDxBuiltInBanks + kNumRainBanks;

extern const uint8_t kRainBanks[kNumRainBanks][poly4::kDxBankSize];

// Level of each voice, in quarter dB (rain_voice_trim.inc).
extern const int8_t kRainVoiceTrim[kNumRainBanks][poly4::kDxVoicesPerBank];

// The DX7 banks a lane can play: 0-4 Overcast's, 5-8 Rain's.
inline const uint8_t* LaneBank(int index) {
  CONSTRAIN(index, 0, kNumLaneBanks - 1);
  return index < poly4::kNumDxBuiltInBanks
      ? poly4::kDxBuiltInBanks[index]
      : kRainBanks[index - poly4::kNumDxBuiltInBanks];
}

inline const int8_t* LaneBankTrim(int index) {
  CONSTRAIN(index, 0, kNumLaneBanks - 1);
  return index < poly4::kNumDxBuiltInBanks
      ? poly4::kDxVoiceTrim[index]
      : kRainVoiceTrim[index - poly4::kNumDxBuiltInBanks];
}

}  // namespace rain

#endif  // RAIN_DSP_RAIN_BANKS_H_
