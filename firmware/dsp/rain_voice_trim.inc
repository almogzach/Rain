// Level of each voice of Rain's own DX7 banks, in quarter dB: measured through
// a lane (sound -> filter), every voice within 0.3 dB of its bank's median and
// the banks at the level of the built-in ones.
const int8_t kRainVoiceTrim[kNumRainBanks][poly4::kDxVoicesPerBank] = {
  {-14, 12, 6, 17, 9, -3, -10, -10, -38, -39, -23, 1, -27, -3, -7, -12, -12, -9, 28, 1, 5, 12, 6, 34, 22, 27, 45, 48, 33, -16, -1, 32},
  {-16, -14, -30, -15, -7, -2, 2, -14, 1, 15, 2, 13, 7, 6, 14, -1, 4, 4, 5, -32, 2, 0, 1, 0, 24, -2, -13, 4, 23, 9, 4, -29},
  {14, 15, 13, 14, 23, 15, 28, 14, 14, 16, 14, 25, 4, 22, 31, 8, 17, 1, 3, 14, -22, 3, 15, 11, 12, 9, -8, 29, 7, 43, 48, 16},
  {14, 18, 33, 18, 4, 17, 0, -1, 2, 13, -6, 3, 11, 26, 17, 0, 3, 15, 2, -10, -9, 14, -12, -10, 19, -10, -9, -13, -4, 21, 2, 1},
};
