// Rain — picks a factory preset's loop seed (host only).
//
//   build/rain_test/seed_search <preset 1-8> [seconds] [candidates] [--show seed]
//
// With a locked or shuffled loop, the few loop entries decide how often each
// lane plays: an unlucky seed can leave a lane almost silent. For every
// candidate seed this runs the generator alone over the preset and scores how
// far each lane's note count is from what its density asks for; it prints the
// best seeds, and with --show, the opening notes of one seed per lane.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "rain/controls.h"
#include "rain/generator.h"
#include "rain/presets.h"
#include "rain/state.h"

using namespace rain;

static const char* kNoteNames[12] = {
  "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };

struct Result {
  uint32_t seed;
  float score;
  int count[kNumLanes];
};

static void Run(int preset, uint32_t seed, float seconds, int* count,
                float* expected, bool show) {
  static State state;
  static CalibrationData calibration;
  static Controls controls;
  static Generator generator;
  DefaultState(&state);
  FactoryPreset(preset, &state);
  calibration.pitch_offset = 66.67f;
  calibration.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) calibration.offset[i] = 0.505f;
  controls.Init(&calibration, &state);
  generator.Init(seed);
  int blocks = static_cast<int>(seconds * 1000.0f);
  int steps[kNumLanes] = { 0, 0, 0, 0 };
  int shown[kNumLanes] = { 0, 0, 0, 0 };
  char line[kNumLanes][512];
  for (int l = 0; l < kNumLanes; ++l) line[l][0] = 0;
  for (int l = 0; l < kNumLanes; ++l) count[l] = 0;
  int last_step[kNumLanes] = { -1, -1, -1, -1 };
  for (int b = 0; b < blocks; ++b) {
    controls.BuildParams();
    NoteEvent events[kNumLanes];
    generator.Process(controls.generator_params(), events);
    for (int l = 0; l < kNumLanes; ++l) {
      int step = generator.lane_step(l);
      if (step != last_step[l]) {
        last_step[l] = step;
        ++steps[l];
      }
      if (events[l].on) {
        ++count[l];
        if (show && shown[l] < 24) {
          int note = static_cast<int>(floorf(events[l].note + 0.5f));
          char buf[16];
          snprintf(buf, sizeof(buf), "%s%d ", kNoteNames[note % 12], note / 12 - 1);
          strncat(line[l], buf, sizeof(line[l]) - strlen(line[l]) - 1);
          ++shown[l];
        }
      }
    }
  }
  for (int l = 0; l < kNumLanes; ++l) {
    float d = state.lane[l][LANE_DENSITY];
    float chance = d < 0.02f ? 0.0f : d * (0.6f + 0.4f * d);
    expected[l] = static_cast<float>(steps[l]) * chance;
    if (show) printf("  lane %d (%3d steps, %3d notes, expected %5.1f): %s\n",
                     l + 1, steps[l], count[l], expected[l], line[l]);
  }
}

int main(int argc, char** argv) {
  if (argc < 2) {
    fprintf(stderr, "usage: seed_search <preset 1-8> [seconds] [candidates] [--show seed]\n");
    return 1;
  }
  int preset = atoi(argv[1]) - 1;
  float seconds = argc > 2 && argv[2][0] != '-' ? static_cast<float>(atof(argv[2])) : 60.0f;
  int candidates = argc > 3 && argv[3][0] != '-' ? atoi(argv[3]) : 400;
  for (int i = 2; i < argc; ++i) {
    if (!strcmp(argv[i], "--show") && i + 1 < argc) {
      uint32_t seed = static_cast<uint32_t>(strtoul(argv[i + 1], NULL, 0));
      int count[kNumLanes];
      float expected[kNumLanes];
      printf("preset %d %s, seed 0x%08x:\n", preset + 1, PresetName(preset), seed);
      Run(preset, seed, seconds, count, expected, true);
      return 0;
    }
  }
  const int kKeep = 8;
  Result best[kKeep];
  for (int i = 0; i < kKeep; ++i) best[i].score = 1e9f;
  uint32_t x = PresetSeed(preset) ? PresetSeed(preset) : 1;
  for (int c = 0; c < candidates; ++c) {
    uint32_t seed = c == 0 ? PresetSeed(preset) : x;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    int count[kNumLanes];
    float expected[kNumLanes];
    Run(preset, seed, seconds, count, expected, false);
    float score = 0.0f;
    for (int l = 0; l < kNumLanes; ++l) {
      score += fabsf(logf((count[l] + 1.0f) / (expected[l] + 1.0f)));
    }
    if (c == 0) {
      printf("current seed 0x%08x score %.2f counts %d/%d/%d/%d\n", seed, score,
             count[0], count[1], count[2], count[3]);
    }
    for (int i = 0; i < kKeep; ++i) {
      if (score < best[i].score) {
        for (int j = kKeep - 1; j > i; --j) best[j] = best[j - 1];
        best[i].seed = seed;
        best[i].score = score;
        memcpy(best[i].count, count, sizeof(count));
        break;
      }
    }
  }
  for (int i = 0; i < kKeep; ++i) {
    printf("seed 0x%08x score %.2f counts %d/%d/%d/%d\n", best[i].seed,
           best[i].score, best[i].count[0], best[i].count[1],
           best[i].count[2], best[i].count[3]);
  }
  return 0;
}
