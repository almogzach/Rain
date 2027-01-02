// Rain — host tests: scales, generator, lanes, saved record, controls,
// CPU governor, presets.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <vector>

#include "stmlib/utils/random.h"

#include "rain/controls.h"
#include "rain/dsp/rain_banks.h"
#include "rain/dsp/rain_processor.h"
#include "rain/generator.h"
#include "rain/presets.h"
#include "rain/scales.h"
#include "rain/settings.h"
#include "rain/state.h"
#include "rain/ui.h"

using namespace rain;

static int failures = 0;
static int checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; \
    printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static GeneratorParams BaseParams() {
  GeneratorParams p;
  memset(&p, 0, sizeof(p));
  for (int l = 0; l < kNumLanes; ++l) {
    p.lane[l].density = 0.0f;
    p.lane[l].range = 0.5f;
    p.lane[l].rate = 6;        // x1
    p.lane[l].register_ = 2;
  }
  p.root = 24.0f;
  p.scale = 1;
  p.steps = 0.0f;
  p.lock = 0.0f;
  p.length = 7;              // 8
  p.tempo = 0.5f;
  p.tempo_ratio = 3;
  p.gate = 0.5f;
  return p;
}

static void TestScales() {
  int8_t n[7];
  int c = ActiveNotes(1, 0.0f, n);
  CHECK(c == 7 && n[0] == 0 && n[1] == 2 && n[2] == 3 && n[3] == 5 && n[4] == 7 &&
        n[5] == 9 && n[6] == 10, "dorian, all notes (%d)", c);
  c = ActiveNotes(1, 1.0f, n);
  CHECK(c == 1 && n[0] == 0, "steps full: root only (%d)", c);
  c = ActiveNotes(8, 0.0f, n);
  CHECK(c == 5 && n[1] == 3 && n[4] == 10, "minor pentatonic");
  c = ActiveNotes(1, 0.55f, n);
  CHECK(c >= 3 && c <= 5, "steps half: a few strong notes (%d)", c);
  ActiveNotes(1, 0.0f, n);
  CHECK(DegreeToSemitones(n, 7, -1) == -2, "degree -1 = a tone down");
  CHECK(DegreeToSemitones(n, 7, 7) == 12, "degree 7 = octave");
  CHECK(DegreeToSemitones(n, 7, -8) == -14, "degree -8");
}

// Runs the generator for `blocks`, collecting lane notes.
static void Run(Generator* g, GeneratorParams* p, int blocks,
                std::vector<float>* notes, int lane, int clock_ms = 0,
                std::vector<int>* times = NULL) {
  for (int b = 0; b < blocks; ++b) {
    p->clock_edge = clock_ms > 0 && (b % clock_ms) == 0;
    NoteEvent e[kNumLanes];
    g->Process(*p, e);
    if (e[lane].on) {
      if (notes) notes->push_back(e[lane].note);
      if (times) times->push_back(b);
    }
  }
}

static void TestGeneratorClock() {
  Generator g;
  g.Init();
  GeneratorParams p = BaseParams();
  p.lane[0].density = 1.0f;
  std::vector<float> notes;
  Run(&g, &p, 10000, &notes, 0);
  CHECK(fabsf(g.tick_ms() - 30000.0f / (30.0f * sqrtf(6.0f))) < 1.0f,
        "internal tick at noon (%.1f ms)", g.tick_ms());
  CHECK(notes.size() >= 23 && notes.size() <= 26, "x1, density 1: a note per tick (%d)",
        static_cast<int>(notes.size()));
  // Rates.
  int expect[3][2] = { { 8, 2 }, { 3, 0 }, { 10, 4 } };  // index, per tick (0 = 1/4)
  for (int i = 0; i < 3; ++i) {
    Generator h;
    h.Init();
    GeneratorParams q = BaseParams();
    q.lane[1].density = 1.0f;
    q.lane[1].rate = expect[i][0];
    std::vector<float> n2;
    Run(&h, &q, 20000, &n2, 1);
    float ticks = 20000.0f / h.tick_ms();
    float per_tick = static_cast<float>(n2.size()) / ticks;
    float want = expect[i][1] ? static_cast<float>(expect[i][1]) : 0.25f;
    CHECK(fabsf(per_tick - want) < 0.1f * want + 0.05f, "rate %d: %.2f notes per tick (want %.2f)",
          expect[i][0], per_tick, want);
  }
  // External clock: present after two edges, follows the period and ratio.
  Generator e;
  e.Init();
  GeneratorParams q = BaseParams();
  q.lane[0].density = 1.0f;
  std::vector<int> times;
  Run(&e, &q, 3000, NULL, 0, 200, &times);
  CHECK(e.external(), "external clock detected");
  CHECK(fabsf(e.tick_ms() - 200.0f) < 2.0f, "external tick %.1f ms", e.tick_ms());
  int late = 0;
  for (size_t i = 0; i < times.size(); ++i) {
    // Notes on the clock (edges at multiples of 200 blocks).
    if (times[i] > 600 && (times[i] % 200) != 0) ++late;
  }
  CHECK(late == 0, "external x1: notes land on the clock edges (%d off)", late);
  q.tempo_ratio = 4;  // x2
  Run(&e, &q, 2000, NULL, 0, 200);
  CHECK(fabsf(e.tick_ms() - 100.0f) < 2.0f, "ratio x2: tick %.1f ms", e.tick_ms());
  Run(&e, &q, 1000, NULL, 0, 0);
  CHECK(!e.external() && !e.playing(), "clock stops: the notes stop");
}

static void TestNotes() {
  Generator g;
  g.Init();
  GeneratorParams p = BaseParams();
  p.lane[0].density = 1.0f;
  p.lane[0].range = 1.0f;
  p.scale = 9;  // Hijaz: 0 1 4 5 7 8 10
  std::vector<float> notes;
  Run(&g, &p, 60000, &notes, 0);
  bool in_scale = true;
  float lo = 999.0f, hi = -999.0f;
  for (size_t i = 0; i < notes.size(); ++i) {
    int pc = (static_cast<int>(notes[i]) - 24) % 12;
    if (pc < 0) pc += 12;
    static const bool kHijaz[12] = { 1,1,0,0,1,1,0,1,1,0,1,0 };
    if (!kHijaz[pc]) in_scale = false;
    if (notes[i] < lo) lo = notes[i];
    if (notes[i] > hi) hi = notes[i];
  }
  CHECK(in_scale, "every note in the scale");
  CHECK(lo >= 60.0f - 25.0f && hi <= 60.0f + 25.0f && hi - lo > 20.0f,
        "range 1: two octaves each way of C4 (%.0f..%.0f)", lo, hi);
  // Range 0: always the register's root.
  Generator h;
  h.Init();
  p.lane[0].range = 0.0f;
  notes.clear();
  Run(&h, &p, 10000, &notes, 0);
  bool root = true;
  for (size_t i = 0; i < notes.size(); ++i) root = root && notes[i] == 60.0f;
  CHECK(root && !notes.empty(), "range 0: the register's root only");
  // Density 0: silent.
  p.lane[0].density = 0.0f;
  notes.clear();
  Run(&h, &p, 10000, &notes, 0);
  CHECK(notes.empty(), "density 0: no notes");
}

static void TestLock() {
  Generator g;
  g.Init();
  GeneratorParams p = BaseParams();
  p.lane[0].density = 1.0f;
  p.lane[0].range = 0.8f;
  p.length = 5;  // 6 steps
  std::vector<float> notes;
  Run(&g, &p, 8000, &notes, 0);   // random: fill the loop
  p.hold = true;
  notes.clear();
  Run(&g, &p, 30000, &notes, 0);
  int length = Generator::Length(p.length);
  bool repeats = notes.size() > static_cast<size_t>(3 * length);
  for (size_t i = length; i < notes.size(); ++i) {
    repeats = repeats && notes[i] == notes[i - length];
  }
  CHECK(repeats, "held: the loop of %d notes repeats", length);
  // LOCK at noon: also locked.
  p.hold = false;
  p.lock = 0.5f;
  std::vector<float> locked;
  Run(&g, &p, 30000, &locked, 0);
  bool still = true;
  for (size_t i = length; i < locked.size(); ++i) still = still && locked[i] == locked[i - length];
  CHECK(still, "lock at noon: locked");
  // Fully random: does not repeat.
  p.lock = 0.0f;
  std::vector<float> fresh;
  Run(&g, &p, 30000, &fresh, 0);
  int same = 0;
  for (size_t i = length; i < fresh.size(); ++i) same += fresh[i] == fresh[i - length];
  CHECK(same < static_cast<int>(fresh.size()) / 2, "lock 0: fresh notes (%d of %d repeat)",
        same, static_cast<int>(fresh.size()));
  // Shuffled: only notes of the loop.
  p.lock = 0.5f;
  std::vector<float> loop;
  Run(&g, &p, 10000, &loop, 0);
  p.lock = 1.0f;
  std::vector<float> shuffled;
  Run(&g, &p, 30000, &shuffled, 0);
  bool subset = true;
  int moved = 0;
  for (size_t i = 0; i < shuffled.size(); ++i) {
    bool found = false;
    for (int k = 0; k < length; ++k) found = found || shuffled[i] == loop[k];
    subset = subset && found;
    if (i >= static_cast<size_t>(length)) moved += shuffled[i] != shuffled[i - length];
  }
  CHECK(subset && moved > 0, "lock full: the loop's notes, reordered (%d moved)", moved);
}

static void TestJitter() {
  Generator g;
  g.Init();
  GeneratorParams p = BaseParams();
  p.lane[0].density = 1.0f;
  p.jitter = 1.0f;
  std::vector<int> times;
  Run(&g, &p, 20000, NULL, 0, 250, &times);
  int worst = 0;
  for (size_t i = 0; i < times.size(); ++i) {
    if (times[i] < 1000) continue;
    int offset = times[i] % 250;
    if (offset > worst) worst = offset;
  }
  CHECK(worst > 20 && worst <= 115, "jitter: up to 45%% of a step late (%d ms of 250)", worst);
}

static void TestRecord() {
  State s, t;
  DefaultState(&s);
  s.lane[2][LANE_RANGE] = 0.25f;
  s.global[G_SCALE] = StepValue(9, kNumScales);
  s.hold = true;
  s.screen = SCREEN_GENERATOR;
  Record r;
  PackRecord(s, &r);
  DefaultState(&t);
  CHECK(UnpackRecord(r, &t), "own record loads");
  CHECK(fabsf(t.lane[2][LANE_RANGE] - 0.25f) < 0.003f && t.hold &&
        t.screen == SCREEN_GENERATOR, "values survive");
  Record overcast;
  memset(&overcast, 0, sizeof(overcast));
  overcast.magic = 0xb7;  // Overcast's record
  overcast.version = 4;
  CHECK(!UnpackRecord(overcast, &t), "Overcast's record is ignored");
  Record beta1 = r;
  beta1.version = 1;
  for (int g = G_DELAY_SEND_1; g <= G_DELAY_SEND_INPUT; ++g) beta1.global[g] = 0;
  CHECK(UnpackRecord(beta1, &t) && t.global[G_DELAY_SEND_1] == 1.0f &&
        t.global[G_DELAY_SEND_3] == 0.0f, "beta 1 save: factory delay sends");
}

static float Rms(const StereoFrame* f, size_t n) {
  double s = 0.0;
  for (size_t i = 0; i < n; ++i) s += 0.5 * (f[i].l * f[i].l + f[i].r * f[i].r);
  return static_cast<float>(sqrt(s / n));
}

static float lane_buffer[kLaneBufferSize];
static const float* last_dry_reference = NULL;
static poly4::fm::Algorithms<6> algorithms;

static void TestLane() {
  poly4::InitSineTable();
  algorithms.Init();
  for (int sound = 0; sound < SOUND_LAST; ++sound) {
    Lane lane;
    lane.Init(lane_buffer, &algorithms);
    LaneSoundParams p;
    p.sound = sound;
    p.volume = 0.5f;
    p.timbre = 0.4f;
    p.character = 0.5f;
    p.cutoff = 0.8f;
    p.attack = 0.1f;
    p.release = 0.5f;
    p.filter_env = 0.0f;
    NoteEvent e = { true, 60.0f, 1.0f, -0.5f, 400 };
    lane.NoteOn(e);
    StereoFrame out[kBlockSize];
    float level = 0.0f, left = 0.0f, right = 0.0f;
    float natural = 0.0f;
    float prev = 0.0f;
    for (int b = 0; b < 300; ++b) {
      memset(out, 0, sizeof(out));
      lane.Render(p, out, kBlockSize);
      for (size_t n = 0; n < kBlockSize; ++n) {
        // Drums: the strike itself is the sharpest thing they do.
        bool counts = b > 150 || (sound >= SOUND_DX_DRUMS && b > 12);
        if (counts && fabsf(out[n].l - prev) > natural) natural = fabsf(out[n].l - prev);
        prev = out[n].l;
      }
      if (b > 50) {
        level += Rms(out, kBlockSize);
        for (size_t n = 0; n < kBlockSize; ++n) {
          left += fabsf(out[n].l);
          right += fabsf(out[n].r);
        }
      }
    }
    level /= 250.0f;
    CHECK(level > 0.005f && level < 1.0f, "sound %d plays (rms %.4f)", sound, level);
    CHECK(left > right, "sound %d panned left", sound);
    // A new note while it sounds: a short fade, no jump.
    NoteEvent f = { true, 67.0f, 1.0f, 0.5f, 400 };
    lane.NoteOn(f);
    float previous_l = out[kBlockSize - 1].l;
    float worst = 0.0f;
    float peak = 0.0f;
    for (int b = 0; b < 40; ++b) {
      memset(out, 0, sizeof(out));
      lane.Render(p, out, kBlockSize);
      for (size_t n = 0; n < kBlockSize; ++n) {
        float d = fabsf(out[n].l - previous_l);
        previous_l = out[n].l;
        if (d > worst) worst = d;
        if (fabsf(out[n].l) > peak) peak = fabsf(out[n].l);
      }
    }
    CHECK(lane.voice_note(0) == 67.0f, "sound %d: the new note plays", sound);
    CHECK(worst < 1.5f * natural + 1e-4f, "sound %d: no click on the new note "
          "(largest step %.4f, the sound's own %.4f)", sound, worst, natural);
    // Shed: silent within a few blocks.
    CHECK(lane.Shed(), "sound %d: shed", sound);
    float tail = 0.0f;
    for (int b = 0; b < 10; ++b) {
      memset(out, 0, sizeof(out));
      lane.Render(p, out, kBlockSize);
      if (b >= 6) tail += Rms(out, kBlockSize);
    }
    CHECK(tail < 1e-3f, "sound %d: silent 6 ms after shedding (%.5f)", sound, tail);
  }
}

static const size_t kDelayBytes = 32000 * 3;
static uint8_t delay_buffer[kDelayBytes];
static int16_t reverb_buffer[poly4::kPlateBufferSize];
static int16_t predelay_buffer[poly4::kPredelaySize];
static float chorus_buffer[2 * poly4::kChorusBufferSize];
static float lane_buffers[kNumLanes * kLaneBufferSize];

static void TestGovernor() {
  Processor processor;
  processor.Init(delay_buffer, kDelayBytes, reverb_buffer, predelay_buffer,
                 chorus_buffer, lane_buffers);
  State s;
  DefaultState(&s);
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  Controls controls;
  controls.Init(&cal, &s);
  ShortFrame in[kBlockSize], out[kBlockSize];
  memset(in, 0, sizeof(in));
  for (int l = 0; l < kNumLanes; ++l) {
    NoteEvent e = { true, 60.0f + l * 3, 1.0f, 0.0f, 3000 };
    processor.NoteOn(l, e);
  }
  for (int b = 0; b < 200; ++b) {
    processor.Process(controls.processor_params(), in, out, kBlockSize, 0.45f);
  }
  processor.set_load(0.95f);
  for (int b = 0; b < 3; ++b) {
    processor.Process(controls.processor_params(), in, out, kBlockSize, 0.45f);
  }
  CHECK(processor.shed_count() == 1, "overload: one lane shed (cooldown)");
  for (int b = 0; b < 20; ++b) {
    processor.Process(controls.processor_params(), in, out, kBlockSize, 0.45f);
  }
  CHECK(processor.shed_count() >= 3, "still overloaded: more lanes shed (%u)",
        processor.shed_count());
  uint32_t n = processor.shed_count();
  processor.set_load(0.5f);
  for (int b = 0; b < 20; ++b) {
    processor.Process(controls.processor_params(), in, out, kBlockSize, 0.45f);
  }
  CHECK(processor.shed_count() == n, "normal load: nothing shed");
}

static float EchoEnergy(float send) {
  static Processor processor;
  processor.Init(delay_buffer, kDelayBytes, reverb_buffer, predelay_buffer,
                 chorus_buffer, lane_buffers);
  State s;
  DefaultState(&s);
  s.global[G_REVERB_MIX] = 0.0f;
  s.global[G_CHORUS_MIX] = 0.0f;
  s.global[G_DELAY_MIX] = 0.6f;
  s.global[G_DELAY_FEEDBACK] = 0.5f;
  s.global[G_DELAY_SEND_1] = send;
  s.lane[0][LANE_RELEASE] = ReleaseValue(0.08f);
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  Controls controls;
  controls.Init(&cal, &s);
  controls.SetDelayTime(300.0f, processor.max_delay());
  ShortFrame in[kBlockSize], out[kBlockSize];
  memset(in, 0, sizeof(in));
  NoteEvent e = { true, 60.0f, 1.0f, 0.0f, 40 };
  processor.NoteOn(0, e);
  double energy = 0.0;
  for (int b = 0; b < 1500; ++b) {
    processor.Process(controls.processor_params(), in, out, kBlockSize, 0.45f);
    if (b > 400) {
      for (size_t n = 0; n < kBlockSize; ++n) energy += fabs(out[n].l) + fabs(out[n].r);
    }
  }
  return static_cast<float>(energy);
}

static void TestDelaySends() {
  float sent = EchoEnergy(1.0f);
  float kept_out = EchoEnergy(0.0f);
  CHECK(sent > 1000.0f && kept_out < 1.0f, "delay send: echoes only from sent lanes "
        "(%.0f sent, %.1f not sent)", sent, kept_out);
}

// Beta 3: chorus and reverb are sends too. Lane 1 plays one short note;
// sends[] = { delay, chorus, reverb } for lane 1, every other lane silent.
// Returns the output energy during the note (blocks 0-100) and in the tail
// (past the echo at 300 ms: blocks 700-1500); *diff = energy of the
// difference from the same note with no sends during the note.
struct SendResult { float note; float tail; float diff; };
static SendResult RenderSends(const float sends[3], float echo_feedback,
                              const float* reference) {
  static Processor processor;
  static float note_out[101 * kBlockSize * 2];
  processor.Init(delay_buffer, kDelayBytes, reverb_buffer, predelay_buffer,
                 chorus_buffer, lane_buffers);
  State s;
  DefaultState(&s);
  s.global[G_DELAY_MIX] = 0.6f;
  s.global[G_DELAY_FEEDBACK] = echo_feedback;
  s.global[G_CHORUS_MIX] = 0.6f;
  s.global[G_REVERB_MIX] = 0.8f;
  s.global[G_REVERB_DECAY] = 0.8f;
  s.global[G_DELAY_SEND_1] = sends[0];
  s.global[G_CHORUS_SEND_1] = sends[1];
  s.global[G_REVERB_SEND_1] = sends[2];
  s.lane[0][LANE_RELEASE] = ReleaseValue(0.08f);
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  Controls controls;
  controls.Init(&cal, &s);
  controls.SetDelayTime(300.0f, processor.max_delay());
  ShortFrame in[kBlockSize], out[kBlockSize];
  memset(in, 0, sizeof(in));
  NoteEvent e = { true, 60.0f, 1.0f, 0.0f, 40 };
  processor.NoteOn(0, e);
  SendResult r = { 0.0f, 0.0f, 0.0f };
  for (int b = 0; b < 1500; ++b) {
    processor.Process(controls.processor_params(), in, out, kBlockSize, 0.45f);
    for (size_t n = 0; n < kBlockSize; ++n) {
      float e2 = fabsf(out[n].l) + fabsf(out[n].r);
      if (b <= 100) {
        r.note += e2;
        size_t k = (b * kBlockSize + n) * 2;
        note_out[k] = out[n].l;
        note_out[k + 1] = out[n].r;
        if (reference) {
          r.diff += fabsf(out[n].l - reference[k]) + fabsf(out[n].r - reference[k + 1]);
        }
      } else if (b >= 700) {
        r.tail += e2;
      }
    }
  }
  if (!reference) {
    static float dry[101 * kBlockSize * 2];
    memcpy(dry, note_out, sizeof(dry));
    r.diff = 0.0f;
    last_dry_reference = dry;
  }
  return r;
}

static void TestEffectSends() {
  const float none[3] = { 0.0f, 0.0f, 0.0f };
  SendResult dry = RenderSends(none, 0.45f, NULL);
  const float* ref = last_dry_reference;
  CHECK(dry.note > 1000.0f && dry.tail < 1.0f,
        "no sends: the lane plays dry, no tail (%.0f / %.1f)", dry.note, dry.tail);
  const float reverb_only[3] = { 0.0f, 0.0f, 1.0f };
  SendResult r = RenderSends(reverb_only, 0.45f, ref);
  CHECK(r.tail > 1000.0f, "reverb send: a reverb tail (%.0f)", r.tail);
  const float chorus_only[3] = { 0.0f, 1.0f, 0.0f };
  SendResult c = RenderSends(chorus_only, 0.45f, ref);
  CHECK(c.diff > 0.1f * dry.note && c.tail < 1.0f,
        "chorus send: chorus on the note, no tail (diff %.0f, tail %.1f)", c.diff, c.tail);
  const float delay_only[3] = { 1.0f, 0.0f, 0.0f };
  SendResult d = RenderSends(delay_only, 0.0f, ref);
  CHECK(d.tail < 1.0f, "delay only, one echo: the echo gets no reverb (tail %.1f)", d.tail);
  const float delay_reverb[3] = { 1.0f, 0.0f, 1.0f };
  SendResult dr = RenderSends(delay_reverb, 0.0f, ref);
  const float reverb_no_delay[3] = { 0.0f, 0.0f, 1.0f };
  SendResult r0 = RenderSends(reverb_no_delay, 0.0f, ref);
  CHECK(dr.tail > r0.tail * 1.05f,
        "delay + reverb: the echo is reverberated too (%.0f vs %.0f)", dr.tail, r0.tail);
  // Old saves: every lane in chorus and reverb, the old dry/wet as a return
  // with the same balance.
  State s, t;
  DefaultState(&s);
  s.global[G_REVERB_MIX] = 0.42f;
  s.global[G_CHORUS_MIX] = 0.15f;
  s.global[G_REVERB_SEND_2] = 0.0f;
  Record rec;
  PackRecord(s, &rec);
  rec.version = 2;
  for (int g = G_CHORUS_SEND_1; g <= G_REVERB_SEND_INPUT; ++g) rec.global[g] = 0;
  DefaultState(&t);
  CHECK(UnpackRecord(rec, &t), "beta 2 save loads");
  bool all = true;
  for (int g = G_CHORUS_SEND_1; g <= G_REVERB_SEND_INPUT; ++g) all = all && t.global[g] == 1.0f;
  CHECK(all, "beta 2 save: every lane in chorus and reverb");
  CHECK(fabsf(t.global[G_REVERB_MIX] - 0.56f) < 0.01f &&
        fabsf(t.global[G_CHORUS_MIX] - 0.152f) < 0.01f,
        "beta 2 save: same reverb and chorus balance (%.3f, %.3f)",
        t.global[G_REVERB_MIX], t.global[G_CHORUS_MIX]);
  PackRecord(s, &rec);
  DefaultState(&t);
  CHECK(UnpackRecord(rec, &t) && t.global[G_REVERB_SEND_2] < 0.01f &&
        fabsf(t.global[G_REVERB_MIX] - 0.42f) < 0.003f, "beta 3 save keeps its sends");
}

static void SetKnob(RawInputs* raw, int knob, float value) {
  static const int kChannel[kNumKnobs] = {
    clouds::ADC_POSITION_POTENTIOMETER_CV, clouds::ADC_SIZE_POTENTIOMETER,
    clouds::ADC_DENSITY_POTENTIOMETER_CV, clouds::ADC_TEXTURE_POTENTIOMETER,
    clouds::ADC_BLEND_POTENTIOMETER };
  bool inverted = knob == KNOB_POSITION || knob == KNOB_DENSITY;
  raw->adc[kChannel[knob]] = inverted ? 1.0f - value : value;
}

static void TestControls() {
  State s;
  DefaultState(&s);
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  Controls c;
  c.Init(&cal, &s);
  RawInputs raw;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) raw.adc[i] = 0.505f;
  raw.adc[clouds::ADC_V_OCT_CV] = (24.0f - 66.67f) / -84.26f;  // 0 V -> 24? only offset
  raw.freeze_gate = raw.trigger_gate = false;
  for (int k = 0; k < kNumKnobs; ++k) SetKnob(&raw, k, 0.5f);
  for (int b = 0; b < 100; ++b) c.Process(raw);
  float density = s.lane[0][LANE_DENSITY];
  float density_2 = s.lane[1][LANE_DENSITY];
  // Turning POSITION up on lane 1: density rises from where it was.
  for (int b = 0; b < 300; ++b) {
    SetKnob(&raw, KNOB_POSITION, 0.5f + 0.5f * b / 300.0f);
    c.Process(raw);
  }
  SetKnob(&raw, KNOB_POSITION, 1.0f);
  for (int b = 0; b < 200; ++b) c.Process(raw);
  CHECK(s.lane[0][LANE_DENSITY] > density + 0.2f && s.lane[0][LANE_DENSITY] > 0.99f,
        "POSITION raises lane 1's density to the top (%.2f -> %.2f)", density,
        s.lane[0][LANE_DENSITY]);
  CHECK(s.lane[1][LANE_DENSITY] == density_2, "lane 2 untouched");
  // Generator screen: POSITION picks the scale, without a jump.
  s.screen = SCREEN_GENERATOR;
  float scale = s.global[G_SCALE];
  for (int b = 0; b < 50; ++b) c.Process(raw);
  CHECK(s.global[G_SCALE] == scale, "a screen change parks the knobs");
  for (int b = 0; b < 300; ++b) {
    SetKnob(&raw, KNOB_POSITION, 1.0f - b / 300.0f);
    c.Process(raw);
  }
  CHECK(c.generator_params().scale == 0, "scale knob down: major (%d)",
        c.generator_params().scale);
  // LOAD layer on a lane: BLEND = sound.
  s.screen = SCREEN_LANES;
  s.lane_index = 2;
  s.load_held = true;
  for (int b = 0; b < 50; ++b) c.Process(raw);
  for (int b = 0; b < 300; ++b) {
    SetKnob(&raw, KNOB_BLEND, 0.5f + 0.5f * b / 300.0f);
    c.Process(raw);
  }
  CHECK(c.processor_params().lane[2].sound == SOUND_LAST - 1, "LOAD + BLEND: sound (%d)",
        c.processor_params().lane[2].sound);
  // Delay page + LOAD: POSITION is lane 1's delay send.
  s.screen = SCREEN_FX;
  s.fx_page = 0;
  s.load_held = true;
  s.lane_index = 0;
  for (int b = 0; b < 50; ++b) c.Process(raw);
  float send = s.global[G_DELAY_SEND_1];
  for (int b = 0; b < 300; ++b) {
    SetKnob(&raw, KNOB_POSITION, 1.0f - b / 300.0f);
    c.Process(raw);
  }
  SetKnob(&raw, KNOB_POSITION, 0.0f);
  for (int b = 0; b < 200; ++b) c.Process(raw);
  CHECK(send == 1.0f && s.global[G_DELAY_SEND_1] < 0.01f &&
        c.processor_params().delay_send[0] < 0.01f,
        "delay page + LOAD + POSITION: lane 1's delay send (%.2f)", s.global[G_DELAY_SEND_1]);
  // Chorus page + LOAD: SIZE is lane 2's chorus send; reverb page + LOAD:
  // BLEND is the audio input's reverb send.
  s.fx_page = 1;
  for (int b = 0; b < 50; ++b) c.Process(raw);
  for (int b = 0; b < 300; ++b) {
    SetKnob(&raw, KNOB_SIZE, 0.5f - 0.5f * b / 300.0f);
    c.Process(raw);
  }
  SetKnob(&raw, KNOB_SIZE, 0.0f);
  for (int b = 0; b < 200; ++b) c.Process(raw);
  CHECK(s.global[G_CHORUS_SEND_2] < 0.01f && c.processor_params().chorus_send[1] < 0.01f &&
        s.global[G_DELAY_SEND_2] == 1.0f,
        "chorus page + LOAD + SIZE: lane 2's chorus send (%.2f)", s.global[G_CHORUS_SEND_2]);
  s.fx_page = 2;
  for (int b = 0; b < 50; ++b) c.Process(raw);
  for (int b = 0; b < 300; ++b) {
    SetKnob(&raw, KNOB_BLEND, 1.0f - b / 300.0f);
    c.Process(raw);
  }
  SetKnob(&raw, KNOB_BLEND, 0.0f);
  for (int b = 0; b < 200; ++b) c.Process(raw);
  CHECK(s.global[G_REVERB_SEND_INPUT] < 0.01f &&
        c.processor_params().reverb_send_input < 0.01f,
        "reverb page + LOAD + BLEND: the input's reverb send (%.2f)",
        s.global[G_REVERB_SEND_INPUT]);
  // Master page (beta 17): the knob alone is lane 1's volume, with LOAD the
  // master's.
  s.fx_page = 3;
  s.load_held = false;
  float volume = s.global[G_VOLUME];
  for (int b = 0; b < 300; ++b) {
    SetKnob(&raw, KNOB_POSITION, b / 300.0f);
    c.Process(raw);
  }
  CHECK(s.global[G_VOLUME] == volume && s.global[G_LANE_VOLUME_1] > 0.9f,
        "master page: POSITION is lane 1's volume, not the master's");
  s.load_held = true;
  float lane_volume = s.global[G_LANE_VOLUME_1];
  for (int b = 0; b < 300; ++b) {
    SetKnob(&raw, KNOB_POSITION, 1.0f - b / 300.0f);
    c.Process(raw);
  }
  CHECK(s.global[G_VOLUME] < 0.1f && s.global[G_LANE_VOLUME_1] == lane_volume,
        "master page + LOAD: POSITION is the master volume, not lane 1's");
  s.fx_page = 0;
  s.load_held = false;
  s.screen = SCREEN_LANES;
  // TRIG: clock edges reach the generator two blocks later.
  raw.trigger_gate = true;
  c.Process(raw);
  bool now = c.generator_params().clock_edge;
  c.Process(raw);
  c.Process(raw);
  CHECK(!now && c.generator_params().clock_edge, "TRIG edge after 2 blocks");
}

static void TestUi() {
  State s;
  DefaultState(&s);
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  Controls c;
  c.Init(&cal, &s);
  Ui ui;
  ui.Init(&s, &c, 200, false, false, BOOT_OK, 0);
  uint32_t t = 0;
  bool up[SWITCH_LAST] = { false, false, false };
  for (; t < 1500; ++t) ui.Tick(t, up);
  auto tap = [&](int sw, uint32_t ms) {
    bool down[SWITCH_LAST] = { false, false, false };
    down[sw] = true;
    for (uint32_t i = 0; i < ms; ++i) ui.Tick(t++, down);
    for (uint32_t i = 0; i < 50; ++i) ui.Tick(t++, up);
  };
  tap(SWITCH_LOAD, 80);
  CHECK(s.lane_index == 1 && s.screen == SCREEN_LANES, "LOAD: next lane");
  tap(SWITCH_MODE, 80);
  CHECK(s.screen == SCREEN_GENERATOR, "MODE: generator");
  tap(SWITCH_MODE, 80);
  CHECK(s.screen == SCREEN_FX && s.fx_page == 0, "MODE: FX page 1");
  tap(SWITCH_MODE, 80); tap(SWITCH_MODE, 80); tap(SWITCH_MODE, 80);
  CHECK(s.screen == SCREEN_FX && s.fx_page == 3, "MODE: FX page 4");
  tap(SWITCH_MODE, 80);
  CHECK(s.screen == SCREEN_GENERATOR, "MODE after page 4: generator");
  tap(SWITCH_LOAD, 80);
  CHECK(s.screen == SCREEN_LANES && s.lane_index == 1, "LOAD: back to the same lane");
  tap(SWITCH_FREEZE, 80);
  CHECK(s.hold, "FREEZE tap: loop held");
  tap(SWITCH_FREEZE, 80);
  CHECK(!s.hold, "FREEZE tap again: released");
  tap(SWITCH_FREEZE, 1200);
  CHECK(s.reverse && !s.hold, "FREEZE hold: reverse delay, hold unchanged");
  tap(SWITCH_MODE, 1600);
  CHECK(!s.octave_lock && s.screen == SCREEN_FX && s.fx_page == 3,
        "MODE hold: the master page");
  tap(SWITCH_LOAD, 80);
  CHECK(s.screen == SCREEN_LANES && s.lane_index == 1, "LOAD: back to the lane");
  // FREEZE + LOAD: save.
  bool both[SWITCH_LAST] = { false, true, false };
  for (int i = 0; i < 30; ++i) ui.Tick(t++, both);
  both[SWITCH_FREEZE] = true;
  for (int i = 0; i < 30; ++i) ui.Tick(t++, both);
  for (int i = 0; i < 50; ++i) ui.Tick(t++, up);
  CHECK(ui.TakeRequest() == UI_REQUEST_SAVE_PRESET && ui.request_slot() == 0 &&
        s.lane_index == 1 && s.hold == false,
        "FREEZE + LOAD: save into the current preset, nothing else");
  // LOAD held while a knob turns: the LOAD layer, no lane change.
  CHECK(!s.load_held, "LOAD released");
  LedFrame frame;
  t += 1100;  // past the save blinks
  uint32_t notes[kNumLanes] = { t - 10, 0, 0, 0 };
  ui.Paint(t, notes, 0.5f, &frame);
  CHECK(frame.green[0] > 0 && frame.red[0] == 0, "lane 1 flashes green on its note");
  CHECK(frame.red[1] > 0 && frame.green[1] > 0, "lane 2 (current) steady orange");
}

// Beta 3: LOAD held on the chorus and reverb pages shows their sends.
static void TestSendLights() {
  State s;
  DefaultState(&s);
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  Controls c;
  c.Init(&cal, &s);
  Ui ui;
  ui.Init(&s, &c, 200, false, false, BOOT_OK, 0);
  uint32_t t = 0;
  bool up[SWITCH_LAST] = { false, false, false };
  for (; t < 1500; ++t) ui.Tick(t, up);
  s.screen = SCREEN_FX;
  s.global[G_CHORUS_SEND_3] = 0.0f;
  s.global[G_REVERB_SEND_1] = 0.0f;
  bool load[SWITCH_LAST] = { false, false, false };
  load[SWITCH_LOAD] = true;
  uint32_t notes[kNumLanes] = { 0, 0, 0, 0 };
  LedFrame frame;
  s.fx_page = 1;
  for (int i = 0; i < 200; ++i) ui.Tick(t++, load);
  ui.Paint(t, notes, 0.3f, &frame);
  CHECK(s.load_held && frame.green[0] > 0 && frame.green[2] == 0 && frame.red[2] > 0 &&
        frame.green[3] > 0, "chorus page + LOAD: lane 3 out (dim red), others green");
  s.fx_page = 2;
  ui.Paint(t, notes, 0.3f, &frame);
  CHECK(frame.green[0] == 0 && frame.red[0] > 0 && frame.green[1] > 0,
        "reverb page + LOAD: lane 1 out, others green");
  s.fx_page = 3;
  ui.Paint(t, notes, 0.3f, &frame);
  CHECK(frame.green[3] == 200 && frame.green[0] > 0 && frame.green[0] < 100 &&
        frame.green[0] == frame.green[1] && frame.green[0] == frame.green[2] &&
        frame.red[0] == 0 && frame.red[3] == 0,
        "master page + LOAD: light 4, the others glow green");
  for (int i = 0; i < 50; ++i) ui.Tick(t++, up);
  CHECK(!s.load_held, "LOAD let go");
  s.screen = SCREEN_FX;   // no knob turned: that was a tap, back to the lanes
  ui.set_playing(true);   // stopped, the lights breathe
  ui.Paint(t, notes, 0.3f, &frame);
  CHECK(frame.green[0] > 0 && frame.red[0] == 0 && frame.green[0] == frame.green[3],
        "master page: four lane volumes at noon, green alike");
  uint8_t noon = frame.green[0];
  s.global[G_LANE_VOLUME_1] = 0.0f;
  s.global[G_LANE_VOLUME_2] = 0.25f;
  s.global[G_LANE_VOLUME_3] = 0.8f;
  s.global[G_LANE_VOLUME_4] = 0.51f;
  ui.Paint(t, notes, 0.3f, &frame);
  CHECK(frame.green[0] == 0 && frame.red[0] > 0, "lane 1 silent: dim red");
  CHECK(frame.green[1] > 0 && frame.green[1] < noon && frame.red[1] == 0, "lane 2 lower: dimmer");
  CHECK(frame.green[2] > noon && frame.red[2] == frame.green[2], "lane 3 boosted: orange");
  CHECK(frame.green[3] == noon && frame.red[3] == 0, "lane 4 in the detent: noon");
}


// Beta 4: the eight factory presets.
static void TestPresets() {
  State d;
  DefaultState(&d);
  State p;
  DefaultState(&p);
  FactoryPreset(0, &p);
  bool same = memcmp(p.lane, d.lane, sizeof(p.lane)) == 0 &&
      memcmp(p.global, d.global, sizeof(p.global)) == 0;
  CHECK(same && d.preset == 0, "preset 1 is the power-on factory sound");
  CHECK(PresetSeed(0) == kDefaultSeed, "preset 1 keeps the beta 1-3 loops");
  int scales = 0;
  for (int n = 0; n < kNumPresets; ++n) {
    State s;
    DefaultState(&s);
    s.screen = SCREEN_FX;
    s.lane_index = 3;
    FactoryPreset(n, &s);
    bool in_range = true;
    for (int l = 0; l < kNumLanes; ++l) {
      for (int k = 0; k < LANE_PARAM_LAST; ++k) {
        in_range = in_range && s.lane[l][k] >= 0.0f && s.lane[l][k] <= 1.0f;
      }
    }
    for (int g = 0; g < G_LAST; ++g) {
      in_range = in_range && s.global[g] >= 0.0f && s.global[g] <= 1.0f;
    }
    CHECK(in_range, "preset %d: every value 0..1", n + 1);
    CHECK(s.screen == SCREEN_FX && s.lane_index == 3, "preset %d leaves the panel", n + 1);
    CHECK(PresetName(n) && strlen(PresetName(n)) > 2, "preset %d has a name", n + 1);
    for (int m = 0; m < n; ++m) {
      CHECK(PresetSeed(m) != PresetSeed(n), "presets %d and %d: own seeds", m + 1, n + 1);
      State o;
      DefaultState(&o);
      FactoryPreset(m, &o);
      int scale_m = static_cast<int>(o.global[G_SCALE] * kNumScales);
      int scale_n = static_cast<int>(s.global[G_SCALE] * kNumScales);
      CHECK(scale_m != scale_n, "presets %d and %d: different scales", m + 1, n + 1);
    }
    ++scales;
  }
  CHECK(fabsf(TempoValue(73.4847f) - 0.5f) < 0.001f && fabsf(DecayValue(4.0f) - 0.5f) < 0.001f,
        "unit helpers");
  // STEPS keeps the asked number of notes.
  int8_t notes[8];
  CHECK(ActiveNotes(5, StepsValue(5, 7), notes) == 5 &&
        ActiveNotes(3, StepsValue(6, 7), notes) == 6 &&
        ActiveNotes(10, StepsValue(5, 5), notes) == 5, "StepsValue");
}

static void TestPresetSlots() {
  PresetSlots slots;
  State s;
  slots.Init(NULL, &s);
  State f;
  DefaultState(&f);
  CHECK(slots.active() == 0 && s.preset == 0 && !slots.user(0) &&
        memcmp(s.global, f.global, sizeof(s.global)) == 0, "no bank: preset 1, factory");
  // Edit, save into slot 3 (index 2).
  s.lane[1][LANE_CUTOFF] = 0.1f;
  s.global[G_SCALE] = StepValue(11, kNumScales);
  s.screen = SCREEN_GENERATOR;
  slots.Save(2, &s);
  CHECK(slots.user(2) && slots.active() == 2 && s.preset == 2, "saved into slot 3");
  // Load slot 5: factory preset 5, the panel stays.
  slots.Load(4, &s);
  State p5;
  DefaultState(&p5);
  FactoryPreset(4, &p5);
  CHECK(s.preset == 4 && memcmp(s.global, p5.global, sizeof(s.global)) == 0 &&
        s.screen == SCREEN_GENERATOR, "slot 5: factory preset 5, panel unchanged");
  CHECK(slots.active() == 2, "a load does not change the power-on slot");
  // Back to slot 3: the save.
  s.hold = true;
  slots.Load(2, &s);
  CHECK(fabsf(s.lane[1][LANE_CUTOFF] - 0.1f) < 0.003f &&
        static_cast<int>(s.global[G_SCALE] * kNumScales) == 11 && !s.hold && s.preset == 2,
        "slot 3: the saved sound (loop hold released)");
  // Power-on with that bank: slot 3, as saved (panel too).
  Bank stored = slots.bank();
  PresetSlots again;
  State boot;
  again.Init(&stored, &boot);
  CHECK(boot.preset == 2 && boot.screen == SCREEN_GENERATOR &&
        fabsf(boot.lane[1][LANE_CUTOFF] - 0.1f) < 0.003f, "power-on: the last saved slot");
  // Restore slot 3: factory preset 3, no longer a user slot.
  slots.Restore(2, &s);
  State p3;
  DefaultState(&p3);
  FactoryPreset(2, &p3);
  CHECK(!slots.user(2) && s.preset == 2 &&
        memcmp(s.lane, p3.lane, sizeof(s.lane)) == 0, "restore: factory preset 3");
  // A beta 1-3 record or garbage in the bank's place: factory presets.
  Bank junk;
  memset(&junk, 0xa5, sizeof(junk));
  PresetSlots fresh;
  fresh.Init(&junk, &boot);
  CHECK(fresh.active() == 0 && !fresh.user(0) && boot.preset == 0, "foreign data: factory");
}

static void BrowseRig(State* s, Controls* c, Ui* ui, RawInputs* raw,
                      CalibrationData* cal) {
  DefaultState(s);
  cal->pitch_offset = 66.67f;
  cal->pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal->offset[i] = 0.505f;
  c->Init(cal, s);
  ui->Init(s, c, 200, false, false, BOOT_OK, 0);
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) raw->adc[i] = 0.505f;
  raw->freeze_gate = raw->trigger_gate = false;
  for (int k = 0; k < kNumKnobs; ++k) SetKnob(raw, k, 0.5f);
}

static void TestBrowse() {
  State s;
  Controls c;
  Ui ui;
  RawInputs raw;
  CalibrationData cal;
  BrowseRig(&s, &c, &ui, &raw, &cal);
  uint32_t t = 0;
  bool up[SWITCH_LAST] = { false, false, false };
  bool freeze[SWITCH_LAST] = { false, false, true };
  auto tick = [&](const bool* sw, int ms) {
    for (int i = 0; i < ms; ++i) {
      ui.Tick(t++, sw);
      c.Process(raw);
    }
  };
  tick(up, 1500);
  float density = s.lane[0][LANE_DENSITY];
  // FREEZE held: the current preset shows (light 1 green).
  tick(freeze, 300);
  LedFrame frame;
  uint32_t notes[kNumLanes] = { 0, 0, 0, 0 };
  ui.Paint(t, notes, 0.3f, &frame);
  CHECK(s.freeze_held && frame.green[0] > 0 && frame.red[0] == 0 && frame.green[1] == 0,
        "FREEZE held: preset 1 shows");
  // Turn POSITION right: preset 7 (light 3 orange), POSITION's parameter
  // stays.
  for (int b = 0; b < 300; ++b) {
    SetKnob(&raw, KNOB_POSITION, 0.5f + 0.42f * b / 300.0f);
    tick(freeze, 1);
  }
  tick(freeze, 50);
  ui.Paint(t, notes, 0.3f, &frame);
  int slot = c.browse_slot();
  CHECK(slot == 6, "POSITION to 0.92: slot 7 (%d)", slot + 1);
  CHECK(frame.red[2] > 0 && frame.green[2] > 0 && frame.green[0] == 0, "light 3 orange");
  CHECK(s.lane[0][LANE_DENSITY] == density, "the density did not move");
  tick(up, 50);
  CHECK(ui.TakeRequest() == UI_REQUEST_LOAD_PRESET && ui.request_slot() == 6 && !s.hold,
        "release: load preset 7, the loop hold untouched");
  ui.Paint(t, notes, 0.3f, &frame);
  CHECK(frame.red[2] == 255 && frame.green[2] == 255, "the loaded slot shows");
  // The main loop loads it.
  PresetSlots slots;
  State dummy;
  slots.Init(NULL, &dummy);
  slots.Load(6, &s);
  c.ReanchorKnobs();
  // POSITION turns back a little: the new preset's density moves from where
  // it is (no jump to the knob).
  float loaded = s.lane[0][LANE_DENSITY];
  tick(up, 1000);
  SetKnob(&raw, KNOB_POSITION, 0.9f);
  tick(up, 100);
  CHECK(fabsf(s.lane[0][LANE_DENSITY] - loaded) < 0.05f, "no jump after a load (%.2f -> %.2f)",
        loaded, s.lane[0][LANE_DENSITY]);
  // Browse and come back to the same preset: nothing.
  tick(freeze, 20);
  for (int b = 0; b < 100; ++b) { SetKnob(&raw, KNOB_POSITION, 0.9f - 0.3f * b / 100.0f); tick(freeze, 1); }
  CHECK(c.browse_slot() != 6, "browsed away (%d)", c.browse_slot() + 1);
  for (int b = 0; b < 100; ++b) { SetKnob(&raw, KNOB_POSITION, 0.6f + 0.3f * b / 100.0f); tick(freeze, 1); }
  tick(freeze, 50);
  CHECK(c.browse_slot() == 6, "back on 7 (%d)", c.browse_slot() + 1);
  tick(up, 50);
  CHECK(ui.TakeRequest() == UI_REQUEST_NONE && !s.hold, "back where it started: nothing");
  // FREEZE taps and holds still work.
  tick(freeze, 80); tick(up, 50);
  CHECK(s.hold, "FREEZE tap: hold");
  tick(freeze, 80); tick(up, 50);
  CHECK(!s.hold, "FREEZE tap: released");
  bool reverse = s.reverse;
  tick(freeze, 1200);
  CHECK(s.reverse == reverse, "reverse waits for the release");
  tick(up, 50);
  CHECK(s.reverse != reverse && !s.hold, "FREEZE held 1 s: reverse");
  tick(up, 900);  // past the toggle blinks
  // FREEZE + LOAD after a browse: save into the browsed slot.
  bool both[SWITCH_LAST] = { false, true, true };
  tick(freeze, 20);
  for (int b = 0; b < 100; ++b) { SetKnob(&raw, KNOB_POSITION, 0.9f - 0.9f * b / 100.0f); tick(freeze, 1); }
  tick(freeze, 30);
  CHECK(c.browse_slot() == 0, "browsed to 1 (%d)", c.browse_slot() + 1);
  tick(both, 200);
  ui.Paint(t, notes, 0.3f, &frame);
  CHECK(frame.green[0] > 0 && frame.red[0] == 0, "FREEZE + LOAD: the target slot shows");
  CHECK(ui.TakeRequest() == UI_REQUEST_NONE, "nothing while both are held");
  tick(freeze, 50);
  CHECK(ui.TakeRequest() == UI_REQUEST_SAVE_PRESET && ui.request_slot() == 0,
        "LOAD let go: save into slot 1");
  tick(up, 50);
  CHECK(ui.TakeRequest() == UI_REQUEST_NONE && s.lane_index == 0, "FREEZE let go: nothing more");
  // FREEZE + LOAD held 3 s: factory restore of the current slot, red fill.
  s.preset = 3;
  bool load_only[SWITCH_LAST] = { false, true, false };
  tick(load_only, 20);
  tick(both, 2000);
  ui.Paint(t, notes, 0.3f, &frame);
  CHECK(frame.red[0] == 255 && frame.green[0] == 0 && frame.red[3] == 0,
        "2 s: the red fill half way");
  tick(both, 1100);
  CHECK(ui.TakeRequest() == UI_REQUEST_RESTORE_PRESET && ui.request_slot() == 3,
        "3 s: restore slot 4");
  tick(up, 50);
  CHECK(ui.TakeRequest() == UI_REQUEST_NONE && s.lane_index == 0,
        "release after a restore: nothing, no lane change");
}

static void TestPresetChange() {
  static uint8_t delay_buffer[32000 * 3];
  static int16_t reverb_buffer[poly4::kPlateBufferSize];
  static int16_t predelay_buffer[poly4::kPredelaySize];
  static float chorus_buffer[2 * poly4::kChorusBufferSize];
  static float lane_buffers[kNumLanes * kLaneBufferSize];
  static Processor processor;
  State s;
  DefaultState(&s);
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  Controls c;
  c.Init(&cal, &s);
  Generator g;
  g.Init();
  processor.Init(delay_buffer, sizeof(delay_buffer), reverb_buffer, predelay_buffer,
                 chorus_buffer, lane_buffers);
  ShortFrame in[kBlockSize];
  ShortFrame out[kBlockSize];
  memset(in, 0, sizeof(in));
  auto run = [&](int blocks, float* peak) {
    *peak = 0.0f;
    for (int b = 0; b < blocks; ++b) {
      c.BuildParams();
      NoteEvent e[kNumLanes];
      g.Process(c.generator_params(), e);
      for (int l = 0; l < kNumLanes; ++l) if (e[l].on) processor.NoteOn(l, e[l]);
      c.SetDelayTime(g.tick_ms(), processor.max_delay());
      processor.Process(c.processor_params(), in, out, kBlockSize, 0.45f);
      for (size_t n = 0; n < kBlockSize; ++n) {
        float a = fabsf(out[n].l / 32768.0f);
        if (a > *peak) *peak = a;
      }
    }
  };
  float peak;
  run(8000, &peak);
  CHECK(peak > 0.01f, "preset 1 plays (%.3f)", peak);
  // The main loop's change: fade out, load, reset, reseed, fade in.
  processor.set_mute_time(0.08f);
  processor.set_mute(true);
  run(90, &peak);
  run(5, &peak);
  CHECK(peak == 0.0f, "faded out after 90 ms");
  FactoryPreset(5, &s);
  g.RequestReseed(PresetSeed(5));
  processor.RequestReset();
  run(1, &peak);
  CHECK(!processor.reset_pending(), "reset done in one block");
  bool idle = true;
  for (int l = 0; l < kNumLanes; ++l) idle = idle && processor.lane(l).Idle();
  CHECK(idle, "every lane silent after the reset");
  processor.set_mute_time(0.004f);
  processor.set_mute(false);
  // Nothing plays before the new preset's first notes: no old tails.
  run(1, &peak);
  CHECK(peak == 0.0f, "no tails of the old preset");
  run(6000, &peak);
  CHECK(peak > 0.01f, "preset 6 plays (%.3f)", peak);
  // The same preset loaded twice opens with the same notes.
  Generator a, b;
  a.Init(PresetSeed(3));
  b.Init(1234);
  b.RequestReseed(PresetSeed(3));
  State p4;
  DefaultState(&p4);
  FactoryPreset(3, &p4);
  Controls ca;
  ca.Init(&cal, &p4);
  bool same = true;
  int count = 0;
  for (int blk = 0; blk < 20000; ++blk) {
    NoteEvent ea[kNumLanes], eb[kNumLanes];
    a.Process(ca.generator_params(), ea);
    b.Process(ca.generator_params(), eb);
    for (int l = 0; l < kNumLanes; ++l) {
      if (ea[l].on != eb[l].on || (ea[l].on && ea[l].note != eb[l].note)) same = false;
      if (ea[l].on) ++count;
    }
  }
  CHECK(same && count > 20, "a preset's loops come back the same (%d notes)", count);
}

// Beta 5: the sends, second check. Every source (lanes 1-4 and the audio
// input) into every effect, alone; nothing leaks into an effect it is not
// sent to; LOAD + knob on each page moves its own send; sends survive saves
// and preset loads.
static const int kMatrixBlocks = 1600;
static float matrix_a[kMatrixBlocks * kBlockSize * 2];
static float matrix_b[kMatrixBlocks * kBlockSize * 2];

// source 0-3: a note on that lane, 4: a tone burst at IN. sends[effect]:
// 0 delay, 1 chorus, 2 reverb. returns[effect]: each page's BLEND.
static void RenderMatrix(int source, const float sends[3], const float returns[3],
                         float* out_buffer) {
  static Processor processor;
  // The engines (strings, choir) and the tape delay's drift draw from
  // stmlib's shared random generator: the same seed for every render, so two
  // renders differ only where the routing does.
  stmlib::Random::Seed(0x5eed1234u);
  processor.Init(delay_buffer, kDelayBytes, reverb_buffer, predelay_buffer,
                 chorus_buffer, lane_buffers);
  State s;
  DefaultState(&s);
  for (int l = 0; l < kNumLanes; ++l) {
    s.lane[l][LANE_ATTACK] = AttackValue(0.002f);
    s.lane[l][LANE_RELEASE] = ReleaseValue(0.08f);
  }
  s.global[G_DELAY_FEEDBACK] = 0.3f;
  s.global[G_DELAY_WOW] = 0.0f;
  s.global[G_REVERB_DECAY] = 0.7f;
  for (int i = 0; i <= kNumLanes; ++i) {
    s.global[G_DELAY_SEND_1 + i] = 0.0f;
    s.global[G_CHORUS_SEND_1 + i] = 0.0f;
    s.global[G_REVERB_SEND_1 + i] = 0.0f;
  }
  s.global[G_DELAY_SEND_1 + source] = sends[0];
  s.global[G_CHORUS_SEND_1 + source] = sends[1];
  s.global[G_REVERB_SEND_1 + source] = sends[2];
  s.global[G_DELAY_MIX] = returns[0];
  s.global[G_CHORUS_MIX] = returns[1];
  s.global[G_REVERB_MIX] = returns[2];
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  Controls controls;
  controls.Init(&cal, &s);
  controls.SetDelayTime(250.0f, processor.max_delay());
  ShortFrame in[kBlockSize], out[kBlockSize];
  if (source < kNumLanes) {
    NoteEvent e = { true, 60.0f, 1.0f, 0.0f, 60 };
    processor.NoteOn(source, e);
  }
  float phase = 0.0f;
  for (int b = 0; b < kMatrixBlocks; ++b) {
    for (size_t n = 0; n < kBlockSize; ++n) {
      float x = 0.0f;
      if (source == kNumLanes && b < 60) {
        phase += 440.0f / 32000.0f;
        if (phase >= 1.0f) phase -= 1.0f;
        x = sinf(6.2831853f * phase) * 8000.0f;
      }
      in[n].l = in[n].r = static_cast<short>(x);
    }
    processor.Process(controls.processor_params(), in, out, kBlockSize, 0.45f);
    for (size_t n = 0; n < kBlockSize; ++n) {
      size_t k = (b * kBlockSize + n) * 2;
      out_buffer[k] = out[n].l;
      out_buffer[k + 1] = out[n].r;
    }
  }
}

static float MatrixDiff(const float* a, const float* b, int from_block, int to_block,
                        float* max_abs) {
  float sum = 0.0f;
  float m = 0.0f;
  for (int i = from_block * kBlockSize * 2; i < to_block * static_cast<int>(kBlockSize) * 2; ++i) {
    float d = fabsf(a[i] - b[i]);
    sum += d;
    if (d > m) m = d;
  }
  if (max_abs) *max_abs = m;
  return sum;
}

static float MatrixEnergy(const float* a, int from_block, int to_block) {
  float sum = 0.0f;
  for (int i = from_block * kBlockSize * 2; i < to_block * static_cast<int>(kBlockSize) * 2; ++i) {
    sum += fabsf(a[i]);
  }
  return sum;
}

static void TestSendMatrix() {
  const char* kEffect[3] = { "delay", "chorus", "reverb" };
  const char* kSource[5] = { "lane 1", "lane 2", "lane 3", "lane 4", "input" };
  const float all_returns[3] = { 0.6f, 0.6f, 0.7f };
  for (int src = 0; src <= kNumLanes; ++src) {
    const float none[3] = { 0.0f, 0.0f, 0.0f };
    RenderMatrix(src, none, all_returns, matrix_b);
    float dry = MatrixEnergy(matrix_b, 0, 60);
    float dry_tail = MatrixEnergy(matrix_b, 400, kMatrixBlocks);
    CHECK(dry > 1000.0f && dry_tail < 1.0f, "%s dry: plays, no tail (%.0f, %.1f)",
          kSource[src], dry, dry_tail);
    for (int fx = 0; fx < 3; ++fx) {
      float sends[3] = { 0.0f, 0.0f, 0.0f };
      sends[fx] = 1.0f;
      RenderMatrix(src, sends, all_returns, matrix_a);
      float m;
      float wet = MatrixDiff(matrix_a, matrix_b, 0, kMatrixBlocks, &m);
      CHECK(wet > 0.05f * dry, "%s -> %s: wet sound (%.0f vs dry %.0f)",
            kSource[src], kEffect[fx], wet, dry);
      // The dry sound is the same whatever the sends (the first 8 ms, before
      // any effect returns: chorus excepted, it returns at once).
      if (fx != 1) {
        float d0 = MatrixDiff(matrix_a, matrix_b, 0, 8, NULL);
        CHECK(d0 < 1e-3f * dry, "%s -> %s: the dry sound unchanged (%.3f)",
              kSource[src], kEffect[fx], d0);
      }
      // Nothing reaches the other two effects: their returns on or off, the
      // output is the same.
      float other_off[3] = { all_returns[0], all_returns[1], all_returns[2] };
      for (int o = 0; o < 3; ++o) if (o != fx) other_off[o] = 0.0f;
      RenderMatrix(src, sends, other_off, matrix_b);
      float leak = MatrixDiff(matrix_a, matrix_b, 0, kMatrixBlocks, &m);
      CHECK(leak < 1e-4f * dry + 1.0f, "%s -> %s only: nothing in the other effects (%.2f, max %.2f)",
            kSource[src], kEffect[fx], leak, m);
      // And with its own return off, nothing of it is heard.
      float own_off[3] = { all_returns[0], all_returns[1], all_returns[2] };
      own_off[fx] = 0.0f;
      RenderMatrix(src, sends, own_off, matrix_b);
      RenderMatrix(src, none, own_off, matrix_a);
      float silent = MatrixDiff(matrix_a, matrix_b, 0, kMatrixBlocks, &m);
      CHECK(silent < 1e-4f * dry + 1.0f, "%s -> %s, its level at 0: silent (%.2f)",
            kSource[src], kEffect[fx], silent);
      RenderMatrix(src, none, all_returns, matrix_b);  // the dry reference again
    }
    // Echoes go on into the reverb only when the source sends to the reverb.
    const float d_only[3] = { 1.0f, 0.0f, 0.0f };
    const float d_rev[3] = { 1.0f, 0.0f, 1.0f };
    const float r_only[3] = { 0.0f, 0.0f, 1.0f };
    RenderMatrix(src, d_rev, all_returns, matrix_a);
    float with_echo_reverb = MatrixEnergy(matrix_a, 700, kMatrixBlocks);
    RenderMatrix(src, r_only, all_returns, matrix_a);
    float reverb_alone = MatrixEnergy(matrix_a, 700, kMatrixBlocks);
    RenderMatrix(src, d_only, all_returns, matrix_a);
    float echo_alone = MatrixEnergy(matrix_a, 700, kMatrixBlocks);
    CHECK(with_echo_reverb > 1.05f * (reverb_alone + echo_alone),
          "%s: delay + reverb, the echoes reverberated (%.0f > %.0f + %.0f)",
          kSource[src], with_echo_reverb, reverb_alone, echo_alone);
  }

  // LOAD + knob on each page moves that page's send, and nothing else.
  for (int page = 0; page < 4; ++page) {
    for (int k = 0; k < kNumKnobs; ++k) {
      State s;
      DefaultState(&s);
      CalibrationData cal;
      cal.pitch_offset = 66.67f;
      cal.pitch_scale = -84.26f;
      for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
      Controls c;
      c.Init(&cal, &s);
      RawInputs raw;
      for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) raw.adc[i] = 0.505f;
      raw.freeze_gate = raw.trigger_gate = false;
      for (int kk = 0; kk < kNumKnobs; ++kk) SetKnob(&raw, kk, 0.5f);
      s.screen = SCREEN_FX;
      s.fx_page = page;
      s.load_held = true;
      for (int b = 0; b < 1200; ++b) c.Process(raw);
      State before = s;
      // Towards whichever end is further from the value (some sends start
      // at 0, some at 1).
      int target_param = LayerParam(LAYER_DELAY_SENDS + page, k) - kGlobalBase;
      float target = before.global[target_param] < 0.5f ? 1.0f : 0.0f;
      for (int b = 0; b < 300; ++b) {
        SetKnob(&raw, k, 0.5f + (target - 0.5f) * b / 299.0f);
        c.Process(raw);
      }
      for (int b = 0; b < 50; ++b) c.Process(raw);
      int changed = -1, count = 0;
      for (int g = 0; g < G_LAST; ++g) {
        if (fabsf(s.global[g] - before.global[g]) > 0.05f) {
          changed = g;
          ++count;
        }
      }
      bool lanes_same = memcmp(s.lane, before.lane, sizeof(s.lane)) == 0;
      if (page < 3) {
        int expected = (page == 0 ? G_DELAY_SEND_1 : page == 1 ? G_CHORUS_SEND_1 : G_REVERB_SEND_1) + k;
        CHECK(count == 1 && changed == expected && lanes_same &&
              fabsf(s.global[expected] - target) < 0.05f,
              "page %d, LOAD + knob %d: its send %d to %.0f (got %d, %d changed)",
              page + 1, k + 1, expected, target, changed, count);
      } else {
        static const int kMaster[kNumKnobs] = {
          G_VOLUME, G_WIDTH, G_MASTER_FILTER, G_TAPE, G_OUTPUTS };
        int expected = kMaster[k];
        CHECK(count == 1 && changed == expected && lanes_same &&
              fabsf(s.global[expected] - target) < 0.05f,
              "master page, LOAD + knob %d: %d (got %d, %d changed)", k + 1,
              expected, changed, count);
      }
    }
  }

  // Sends survive a save (record and preset slot) and reach the processor
  // from every factory preset.
  State s;
  DefaultState(&s);
  for (int i = 0; i <= kNumLanes; ++i) {
    s.global[G_DELAY_SEND_1 + i] = 0.1f * i;
    s.global[G_CHORUS_SEND_1 + i] = 1.0f - 0.2f * i;
    s.global[G_REVERB_SEND_1 + i] = (i & 1) ? 1.0f : 0.0f;
  }
  PresetSlots slots;
  State scratch;
  slots.Init(NULL, &scratch);
  slots.Save(5, &s);
  State t;
  DefaultState(&t);
  slots.Load(5, &t);
  bool kept = true;
  for (int g = G_DELAY_SEND_1; g <= G_REVERB_SEND_INPUT; ++g) {
    kept = kept && fabsf(t.global[g] - s.global[g]) < 0.003f;
  }
  CHECK(kept, "all 15 sends survive a save into a preset and a load");
  for (int n = 0; n < kNumPresets; ++n) {
    State p;
    DefaultState(&p);
    FactoryPreset(n, &p);
    CalibrationData cal;
    cal.pitch_offset = 66.67f;
    cal.pitch_scale = -84.26f;
    for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
    Controls c;
    c.Init(&cal, &p);
    c.BuildParams();
    const ProcessorParams& pp = c.processor_params();
    bool same = true;
    for (int l = 0; l < kNumLanes; ++l) {
      same = same && pp.delay_send[l] == p.global[G_DELAY_SEND_1 + l] &&
          pp.chorus_send[l] == p.global[G_CHORUS_SEND_1 + l] &&
          pp.reverb_send[l] == p.global[G_REVERB_SEND_1 + l];
    }
    same = same && pp.delay_send_input == p.global[G_DELAY_SEND_INPUT] &&
        pp.chorus_send_input == p.global[G_CHORUS_SEND_INPUT] &&
        pp.reverb_send_input == p.global[G_REVERB_SEND_INPUT];
    CHECK(same, "preset %d: its sends reach the effects", n + 1);
  }
}

// Beta 6: power-on + MODE shows the input level as the update screen does.
static void TestInputMeter() {
  State s;
  DefaultState(&s);
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  Controls c;
  c.Init(&cal, &s);
  Ui ui;
  ui.Init(&s, &c, 200, false, true, BOOT_OK, 0);
  uint32_t notes[kNumLanes] = { 0, 0, 0, 0 };
  LedFrame frame;
  // The bootloader's bar: index = peak >> 7, db = 8192 log2(index / 16),
  // lights fill at db 8192, 16384, 24576 (x2 in PaintBar).
  struct { int32_t peak; int lit; const char* what; } cases[] = {
    { 1000, 0, "below -24 dBFS: dark" },
    { 3000, 1, "-21 dBFS: light 1 green" },
    { 6000, 2, "-15 dBFS: lights 1-2 green" },
    { 12000, 3, "-9 dBFS: light 3 orange" },
    { 24000, 4, "-3 dBFS: light 4 red" },
  };
  for (const auto& k : cases) {
    ui.set_input_peak(k.peak);
    ui.Paint(5, notes, 0.3f, &frame);
    int lit = 0;
    for (int i = 0; i < 4; ++i) if (frame.red[i] || frame.green[i]) lit = i + 1;
    CHECK(lit == k.lit, "meter: %s (%d lit)", k.what, lit);
  }
  ui.set_input_peak(12000);
  ui.Paint(5, notes, 0.3f, &frame);
  CHECK(frame.green[0] && !frame.red[0] && frame.green[1] && !frame.red[1] &&
        frame.red[2] && frame.green[2], "green, green, orange");
  ui.set_input_peak(30000);
  ui.Paint(5, notes, 0.3f, &frame);
  CHECK(frame.red[3] && !frame.green[3], "the fourth light red");
  // LOAD: the CPU meter instead; MODE: play.
  bool up[SWITCH_LAST] = { false, false, false };
  bool load[SWITCH_LAST] = { false, true, false };
  bool mode[SWITCH_LAST] = { true, false, false };
  uint32_t t = 0;
  for (int i = 0; i < 200; ++i) ui.Tick(t++, up);   // MODE from power-on let go
  for (int i = 0; i < 60; ++i) ui.Tick(t++, load);
  for (int i = 0; i < 50; ++i) ui.Tick(t++, up);
  ui.set_input_peak(0);
  ui.Paint(t, notes, 0.6f, &frame);
  CHECK(frame.red[1] == 255 && frame.green[1] == 255 && frame.red[3] == 0 && frame.green[3] == 0,
        "LOAD: the CPU meter, 60%% (orange, two and a half lights)");
  for (int i = 0; i < 60; ++i) ui.Tick(t++, mode);
  for (int i = 0; i < 50; ++i) ui.Tick(t++, up);
  CHECK(ui.mode() == UI_MODE_NORMAL, "MODE: play");
}

// Beta 9: buttons through the module's own debouncer (clouds::Switches: eight
// 1 ms readings, all closed = pressed, starting out open), with contacts that
// open for a moment under a steady finger.
struct ButtonRig {
  State s;
  CalibrationData cal;
  Controls c;
  Ui ui;
  uint8_t readings[SWITCH_LAST];
  uint32_t t;
  int play_toggles;

  ButtonRig(bool load_at_boot, bool mode_at_boot) {
    DefaultState(&s);
    cal.pitch_offset = 66.67f;
    cal.pitch_scale = -84.26f;
    for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
    c.Init(&cal, &s);
    ui.Init(&s, &c, 200, load_at_boot, mode_at_boot, BOOT_OK, 0);
    memset(readings, 0xff, sizeof(readings));
    t = 0;
    play_toggles = 0;
  }
  void Run(int ms, bool mode, bool load, bool freeze) {
    bool closed[SWITCH_LAST] = { mode, load, freeze };
    bool pressed[SWITCH_LAST];
    for (int n = 0; n < ms; ++n) {
      for (int i = 0; i < SWITCH_LAST; ++i) {
        readings[i] = (readings[i] << 1) | (closed[i] ? 0 : 1);
        pressed[i] = readings[i] == 0;
      }
      ui.Tick(t++, pressed);
      if (ui.TakePlayToggle()) ++play_toggles;
    }
  }
};

static void TestContactGaps() {
  // LOAD held on the lanes: a gap neither ends the hold nor changes lane.
  for (int gap = 1; gap < 30; ++gap) {
    ButtonRig r(false, false);
    r.Run(1500, false, false, false);
    r.Run(200, false, true, false);
    bool held = r.s.load_held;
    r.Run(gap, false, false, false);
    held = held && r.s.load_held;
    for (int i = 0; i < 200; ++i) {
      r.Run(1, false, true, false);
      held = held && r.s.load_held;
    }
    CHECK(held && r.s.lane_index == 0, "LOAD held through a %d ms gap", gap);
    r.Run(60, false, false, false);
    CHECK(!r.s.load_held && r.s.lane_index == 1, "%d ms gap: one lane on release", gap);
  }
  // Two quick taps, 60 ms apart, are still two.
  ButtonRig q(false, false);
  q.Run(1500, false, false, false);
  q.Run(60, false, true, false);
  q.Run(60, false, false, false);
  q.Run(60, false, true, false);
  q.Run(60, false, false, false);
  CHECK(q.s.lane_index == 2, "two quick taps: two lanes on (%d)", q.s.lane_index);
  // MODE + LOAD with a chattering LOAD: one play / stop.
  ButtonRig p(false, false);
  p.Run(1500, false, false, false);
  p.Run(100, true, false, false);
  for (int i = 0; i < 5; ++i) {
    p.Run(40, true, true, false);
    p.Run(1 + 4 * i, true, false, false);
  }
  p.Run(40, true, true, false);
  p.Run(60, false, false, false);
  CHECK(p.play_toggles == 1 && p.s.screen == SCREEN_LANES && p.s.lane_index == 0,
        "MODE + LOAD, noisy contact: one toggle (%d)", p.play_toggles);
  // FREEZE + LOAD with a gap: no early save on the way to the restore.
  ButtonRig f(false, false);
  f.Run(1500, false, false, false);
  f.Run(500, false, true, true);
  f.Run(5, false, false, true);
  f.Run(500, false, true, true);
  CHECK(f.ui.TakeRequest() == UI_REQUEST_NONE, "FREEZE + LOAD, a gap: no save yet");
  f.Run(60, false, false, false);
  CHECK(f.ui.TakeRequest() == UI_REQUEST_SAVE_PRESET, "let go: one save");
}

// Beta 19: MODE held goes to the master page from every screen; MODE + FREEZE
// held switches PITCH to octaves. MODE taps and MODE + LOAD are unchanged.
static void TestModeHold() {
  for (int k = 0; k < 6; ++k) {
    ButtonRig r(false, false);
    r.Run(1500, false, false, false);
    r.s.screen = k == 0 ? SCREEN_LANES : (k == 1 ? SCREEN_GENERATOR : SCREEN_FX);
    r.s.fx_page = k < 2 ? 1 : k - 2;
    int screen = r.s.screen, page = r.s.fx_page;
    r.Run(1400, true, false, false);
    CHECK(r.s.screen == screen && r.s.fx_page == page, "start %d: not before 1.5 s", k);
    r.Run(150, true, false, false);
    CHECK(r.s.screen == SCREEN_FX && r.s.fx_page == 3, "start %d: master page while held", k);
    uint32_t notes[kNumLanes] = { 0, 0, 0, 0 };
    LedFrame f;
    r.ui.Paint(r.t, notes, 0.3f, &f);
    CHECK(f.green[0] > 0 && f.green[1] > 0 && f.green[2] > 0 && f.green[3] > 0,
          "start %d: the lane volumes show at once", k);
    r.Run(3000, true, false, false);
    r.Run(100, false, false, false);
    CHECK(r.s.screen == SCREEN_FX && r.s.fx_page == 3 && !r.s.octave_lock &&
          r.play_toggles == 0, "start %d: still there when let go", k);
    r.Run(80, true, false, false);
    r.Run(100, false, false, false);
    CHECK(r.s.screen == SCREEN_GENERATOR, "start %d: then a tap goes on", k);
  }
  {
    // MODE + LOAD held long: play / stop only.
    ButtonRig r(false, false);
    r.Run(1500, false, false, false);
    r.Run(100, true, false, false);
    r.Run(3000, true, true, false);
    r.Run(100, false, false, false);
    CHECK(r.play_toggles == 1 && r.s.screen == SCREEN_LANES && r.s.lane_index == 0,
          "MODE + LOAD held: one play / stop, same screen");
  }
  {
    // A moving knob (or CV summed with it) does not spoil the hold, but still
    // cancels a tap.
    ButtonRig r(false, false);
    RawInputs in;
    memset(&in, 0, sizeof(in));
    for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) in.adc[i] = 0.5f;
    auto wobble = [&](int ms, bool mode) {
      for (int i = 0; i < ms; ++i) {
        in.adc[clouds::ADC_POSITION_POTENTIOMETER_CV] = (r.t / 100) & 1 ? 0.3f : 0.7f;
        r.c.Process(in);
        r.Run(1, mode, false, false);
      }
    };
    wobble(1500, false);
    wobble(400, true);
    wobble(100, false);
    CHECK(r.s.screen == SCREEN_LANES, "a tap with a knob turned: cancelled");
    wobble(1600, true);
    CHECK(r.s.screen == SCREEN_FX && r.s.fx_page == 3, "a hold with a knob moving: master page");
  }
  // MODE + FREEZE, either one first: octaves, and nothing else.
  for (int first = 0; first < 2; ++first) {
    ButtonRig r(false, false);
    r.Run(1500, false, false, false);
    for (int n = 1; n <= 2; ++n) {
      r.Run(1000, first == 0, false, first == 1);
      r.Run(1400, true, false, true);
      CHECK(r.s.octave_lock == (n == 2), "MODE + FREEZE: not before 1.5 s together");
      r.Run(200, true, false, true);
      CHECK(r.s.octave_lock == (n == 1), "MODE + FREEZE: octaves (%d)", n);
      r.Run(2000, true, false, true);
      r.Run(100, first == 0, false, first == 1);
      r.Run(100, false, false, false);
      CHECK(r.s.octave_lock == (n == 1) && r.s.screen == SCREEN_LANES && !r.s.hold &&
            !r.s.reverse && !r.s.freeze_held && r.ui.TakeRequest() == UI_REQUEST_NONE,
            "MODE + FREEZE: nothing else changed (%d)", n);
    }
    // Both pressed for a moment: each does its tap, as before.
    r.Run(80, true, false, true);
    r.Run(100, false, false, false);
    CHECK(r.s.hold && r.s.screen == SCREEN_GENERATOR && !r.s.octave_lock,
          "quick overlapping taps still work");
  }
}

static void TestPressLight() {
  ButtonRig r(false, false);
  r.Run(1500, false, false, false);
  uint32_t notes[kNumLanes] = { 0, 0, 0, 0 };
  LedFrame f;
  const int screens[] = { SCREEN_LANES, SCREEN_GENERATOR, SCREEN_FX };
  for (int k = 0; k < 3; ++k) {
    r.s.screen = screens[k];
    r.s.fx_page = 3;
    r.Run(10, false, true, false);
    r.ui.Paint(r.t, notes, 0.3f, &f);
    int lit = 0;
    for (int i = 0; i < 4; ++i) lit += f.red[i] >= 60 || f.green[i] >= 60;
    CHECK(lit == 4, "screen %d: four lights 10 ms after LOAD (%d)", k, lit);
    r.Run(1600, false, true, false);
    r.ui.Paint(r.t, notes, 0.3f, &f);
    lit = 0;
    for (int i = 0; i < 4; ++i) lit += f.red[i] >= 60 || f.green[i] >= 60;
    CHECK(lit == 4, "screen %d: still lit while held", k);
    r.Run(60, false, false, false);
    r.ui.Paint(r.t, notes, 0.3f, &f);
    lit = 0;
    for (int i = 0; i < 4; ++i) lit += f.red[i] >= 60 || f.green[i] >= 60;
    // The master page shows its four lane volumes instead, all at noon here
    // (with LOAD down, light 4 is brighter than the others).
    bool volumes = r.s.screen == SCREEN_FX && f.green[0] > 0 &&
        f.green[0] == f.green[3] && f.red[0] == 0 && f.red[3] == 0;
    CHECK(lit < 4 || volumes, "screen %d: back to normal when let go", k);
  }
}

// The level meter for updates stays on however briefly MODE is held at
// power-on, and the calibration waits for a real LOAD press.
static void TestPowerOnHolds() {
  const int holds[] = { 1, 5, 20, 300, 1000, 3000 };
  for (int ms : holds) {
    ButtonRig m(false, true);
    m.Run(ms, true, false, false);
    m.Run(500, false, false, false);
    CHECK(m.ui.mode() == UI_MODE_DIAGNOSTICS, "power-on + MODE %d ms: the meter stays", ms);
    m.Run(100, true, false, false);
    m.Run(100, false, false, false);
    CHECK(m.ui.mode() == UI_MODE_NORMAL, "then MODE: play");
    ButtonRig l(true, false);
    l.Run(ms, false, true, false);
    l.Run(500, false, false, false);
    CHECK(l.ui.mode() == UI_MODE_CALIBRATION_1, "power-on + LOAD %d ms: waits for C1", ms);
  }
}

// The master tape (beta 7): unity gain and no distortion below its threshold
// at every setting (-6 dBFS just past 0, -12 at noon, -18 fully right), soft
// saturation above it, more as TAPE goes up; bypassed at 0.
struct TapeResult { float level_db; float h3_dbc; float peak; };

static TapeResult RunTape(float tape, float amplitude, std::vector<float>* in_out = NULL) {
  Master m;
  m.Init();
  stmlib::Random::Seed(1);
  MasterParams p = { 0.5f, 0.5f, 0.5f, tape };
  const int kPeriod = 128;  // 250 Hz
  const int kBlocks = 2000;  // 2 s
  const int kSkip = 500;  // the tape fades in over a block; settle first
  double re1 = 0, im1 = 0, re3 = 0, im3 = 0;
  float peak = 0.0f;
  int count = 0;
  for (int b = 0; b < kBlocks; ++b) {
    StereoFrame io[kBlockSize];
    for (size_t n = 0; n < kBlockSize; ++n) {
      int t = b * kBlockSize + n;
      io[n].l = io[n].r = amplitude * sinf(6.2831853f * (t % kPeriod) / kPeriod);
    }
    m.Process(p, io, kBlockSize);
    for (size_t n = 0; n < kBlockSize; ++n) {
      if (in_out) in_out->push_back(io[n].l);
      if (b < kSkip) continue;
      int t = b * kBlockSize + n - kBlockSize;  // the master delays one block
      double ph = 6.283185307 * (t % kPeriod) / kPeriod;
      re1 += io[n].l * cos(ph); im1 += io[n].l * sin(ph);
      re3 += io[n].l * cos(3 * ph); im3 += io[n].l * sin(3 * ph);
      if (fabsf(io[n].l) > peak) peak = fabsf(io[n].l);
      ++count;
    }
  }
  double a1 = 2.0 * sqrt(re1 * re1 + im1 * im1) / count;
  double a3 = 2.0 * sqrt(re3 * re3 + im3 * im3) / count;
  TapeResult r;
  r.level_db = 20.0f * log10f(static_cast<float>(a1 / amplitude));
  r.h3_dbc = 20.0f * log10f(static_cast<float>(a3 / a1) + 1e-12f);
  r.peak = peak;
  return r;
}

static void TestTape() {
  // Bypassed at 0: the input comes out unchanged, one block late.
  std::vector<float> out;
  RunTape(0.0f, 0.3f, &out);
  float worst = 0.0f;
  for (size_t i = kBlockSize; i < out.size(); ++i) {
    int t = i - kBlockSize;
    float x = 0.3f * sinf(6.2831853f * (t % 128) / 128);
    if (fabsf(out[i] - x) > worst) worst = fabsf(out[i] - x);
  }
  CHECK(worst < 1e-6f, "tape 0: bypassed (%g)", worst);

  // -20 dBFS: unity gain and clean at every setting.
  const float settings[] = { 0.05f, 0.15f, 0.25f, 0.5f, 0.75f, 1.0f };
  for (float t : settings) {
    TapeResult r = RunTape(t, 0.1f);
    CHECK(fabsf(r.level_db) < 0.05f, "tape %.2f: -20 dBFS keeps its level (%+.3f dB)", t, r.level_db);
    CHECK(r.h3_dbc < -80.0f, "tape %.2f: -20 dBFS clean (H3 %.1f dBc)", t, r.h3_dbc);
  }
  // Just below the threshold: still clean (-7 dBFS at 0.1, -13 at noon).
  TapeResult r = RunTape(0.1f, 0.44f);
  CHECK(r.h3_dbc < -80.0f && fabsf(r.level_db) < 0.05f, "tape 0.1: -7 dBFS clean (H3 %.1f dBc)", r.h3_dbc);
  r = RunTape(0.5f, 0.22f);
  CHECK(r.h3_dbc < -80.0f && fabsf(r.level_db) < 0.05f, "tape noon: -13 dBFS clean (H3 %.1f dBc)", r.h3_dbc);
  // Above it: saturation, rising with TAPE; the peaks come down.
  float previous = -200.0f;
  for (float t : { 0.5f, 0.75f, 1.0f }) {
    TapeResult s = RunTape(t, 0.5f);
    CHECK(s.h3_dbc > previous + 3.0f, "tape %.2f: -6 dBFS saturates more (H3 %.1f dBc)", t, s.h3_dbc);
    CHECK(s.peak < 0.5f, "tape %.2f: -6 dBFS peaks come down (%.3f)", t, s.peak);
    previous = s.h3_dbc;
  }
  CHECK(previous > -30.0f, "tape full: -6 dBFS clearly saturated (H3 %.1f dBc)", previous);
}

// Beta 8: play and stop, from the buttons to the output, wired as rain.cc
// wires them (SysTick: Ui -> generator; audio block: generator -> processor;
// main loop: preset changes under the mute).
struct Module {
  uint8_t delay_buffer[32000 * 3];
  int16_t reverb_buffer[poly4::kPlateBufferSize];
  int16_t predelay_buffer[poly4::kPredelaySize];
  float chorus_buffer[2 * poly4::kChorusBufferSize];
  float lane_buffers[kNumLanes * kLaneBufferSize];
  State s;
  CalibrationData cal;
  Controls c;
  Generator g;
  Processor p;
  Ui ui;
  RawInputs raw;
  uint32_t t;
  int clock_ms;      // 0 = no clock at TRIG
  int32_t input;     // level at IN L/R
  // Of the last Run():
  int notes;
  int first_note;    // ms from the start of the run, -1 = none
  float peak;        // whole run
  float end_peak;    // its last 50 ms

  void PowerOn() {
    DefaultState(&s);
    for (int l = 0; l < kNumLanes; ++l) s.lane[l][LANE_DENSITY] = 1.0f;
    s.lane[0][LANE_RATE] = StepValue(6, kNumRates);   // x1
    s.global[G_JITTER] = 0.0f;
    cal.pitch_offset = 66.67f;
    cal.pitch_scale = -84.26f;
    for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) {
      cal.offset[i] = 0.505f;
      raw.adc[i] = 0.505f;
    }
    raw.freeze_gate = raw.trigger_gate = false;
    t = 0;
    clock_ms = 0;
    input = 0;
    p.Init(delay_buffer, sizeof(delay_buffer), reverb_buffer, predelay_buffer,
           chorus_buffer, lane_buffers);
    g.Init(PresetSeed(0));
    g.WaitForClock();
    p.StartStopped();
    c.Init(&cal, &s);
    ui.Init(&s, &c, 200, false, false, BOOT_OK, 0);
  }

  void Run(int ms, bool mode = false, bool load = false) {
    notes = 0;
    first_note = -1;
    peak = end_peak = 0.0f;
    bool pressed[SWITCH_LAST] = { mode, load, false };
    ShortFrame in[kBlockSize];
    ShortFrame out[kBlockSize];
    for (int b = 0; b < ms; ++b, ++t) {
      ui.Tick(t, pressed);
      if (ui.TakePlayToggle()) g.RequestPlayToggle();
      ui.set_playing(g.playing());
      raw.trigger_gate = clock_ms && (b % clock_ms) < 5;
      c.Process(raw);
      NoteEvent e[kNumLanes];
      g.Process(c.generator_params(), e);
      p.set_playing(g.playing());
      for (int l = 0; l < kNumLanes; ++l) {
        if (!e[l].on) continue;
        p.NoteOn(l, e[l]);
        ++notes;
        if (first_note < 0) first_note = b;
      }
      c.set_external_clock(g.external());
      c.SetDelayTime(g.tick_ms(), p.max_delay());
      for (size_t n = 0; n < kBlockSize; ++n) {
        in[n].l = in[n].r = static_cast<short>((n & 16) ? input : -input);
      }
      p.Process(c.processor_params(), in, out, kBlockSize, 0.45f);
      for (size_t n = 0; n < kBlockSize; ++n) {
        float a = fabsf(out[n].l / 32768.0f);
        if (a > peak) peak = a;
        if (b >= ms - 50 && a > end_peak) end_peak = a;
      }
    }
  }
  // MODE + LOAD, one after the other as fingers do.
  void PressPlay(bool load_first = false) {
    Run(20, !load_first, load_first);
    Run(80, true, true);
    int n = notes;
    Run(20, load_first, !load_first);
    Run(30);
    notes += n;
  }
};

static void TestPlayStop() {
  static Module m;
  // Power-on: quiet, whatever is at IN, until MODE + LOAD.
  m.PowerOn();
  m.input = 8000;
  m.Run(8000);
  CHECK(m.notes == 0 && m.peak == 0.0f, "power-on: silent (%d notes, peak %.4f)", m.notes, m.peak);
  m.input = 0;
  LedFrame dim, full;
  uint32_t none[kNumLanes] = { 0, 0, 0, 0 };
  m.ui.Paint(kBreathTime * 100, none, 0.5f, &dim);
  m.ui.Paint(kBreathTime * 100 + kBreathTime / 2, none, 0.5f, &full);
  CHECK(dim.red[0] > 0 && dim.red[0] < 40 && full.red[0] == 200, "stopped: the lights breathe (%d-%d)",
        dim.red[0], full.red[0]);
  int lane = m.s.lane_index;
  m.PressPlay();
  CHECK(m.g.playing() && m.notes > 0, "MODE + LOAD: plays at once");
  m.Run(4000);
  CHECK(m.notes > 5 && m.peak > 0.01f, "its own tempo goes on (%d notes, %.3f)", m.notes, m.peak);
  m.ui.Paint(kBreathTime * 100, none, 0.5f, &dim);
  CHECK(dim.red[0] == 200, "playing: steady lights");
  // Stop: no new notes, silent after the fade; LOAD first works too.
  m.PressPlay(true);
  CHECK(!m.g.playing() && m.s.screen == SCREEN_LANES && m.s.lane_index == lane && !m.s.octave_lock,
        "MODE + LOAD again: stopped, same screen and lane");
  m.Run(400);
  CHECK(m.notes == 0 && m.end_peak > 0.0f, "a fade, not a cut");
  m.Run(1600);
  m.input = 8000;
  m.Run(5000);
  CHECK(m.notes == 0 && m.peak == 0.0f, "silent after the fade, input too (%.5f)", m.peak);
  m.input = 0;
  // A preset change while stopped (mute on and off): still silent.
  m.p.set_mute(true);
  m.Run(90);
  FactoryPreset(3, &m.s);
  m.p.RequestReset();
  m.Run(5);
  m.p.set_mute(false);
  m.Run(3000);
  CHECK(m.notes == 0 && m.peak == 0.0f, "a preset loaded while stopped stays silent");
  // Stopped by hand: a clock does not start it.
  m.clock_ms = 200;
  m.Run(4000);
  CHECK(m.notes == 0 && m.peak == 0.0f && m.g.external(), "stopped by hand: a clock does not start it");
  m.PressPlay();
  m.Run(2000);
  CHECK(m.g.playing() && m.notes > 0, "by hand again: plays");
  // Held 5 s: once only, no octave lock.
  m.Run(20, true, false);
  m.Run(5000, true, true);
  CHECK(!m.g.playing() && !m.s.octave_lock, "held: one toggle, nothing else");

  // A clock starts it from its first pulse, and stops it.
  m.PowerOn();
  m.Run(3000);
  m.clock_ms = 250;
  m.Run(4000);
  CHECK(m.first_note >= 0 && m.first_note <= kClockDelayBlocks, "clock: plays from the first pulse (%d ms)", m.first_note);
  CHECK(fabsf(m.g.tick_ms() - 250.0f) < 3.0f, "and follows it (%.1f ms)", m.g.tick_ms());
  m.clock_ms = 0;
  m.Run(3500);
  CHECK(!m.g.playing() && m.end_peak == 0.0f, "clock stops: silent");
  CHECK(fabsf(m.g.tick_ms() - 250.0f) < 3.0f, "echoes keep the clock's time while fading");
  m.Run(10000);
  CHECK(m.notes == 0 && m.peak == 0.0f, "and it stays silent");
  m.clock_ms = 500;
  m.Run(4000);
  CHECK(m.first_note >= 0 && m.first_note <= kClockDelayBlocks && fabsf(m.g.tick_ms() - 500.0f) < 5.0f,
        "clock back, slower: plays from the first pulse, follows it");
  // A single stray pulse fades out again.
  m.clock_ms = 0;
  m.Run(10000);
  m.clock_ms = 100000;
  m.Run(7000);
  CHECK(!m.g.playing() && m.end_peak == 0.0f, "one pulse alone: silent again");
}

// Beta 8: the generator's clock at the start and stop.
static void TestPlayClock() {
  GeneratorParams p = BaseParams();
  p.lane[0].density = 1.0f;
  // From power-on, every clock speed: a note on each pulse, none between.
  const int periods[] = { 20, 60, 125, 333, 1000, 1500, 3000 };
  for (size_t i = 0; i < sizeof(periods) / sizeof(periods[0]); ++i) {
    Generator g;
    g.Init();
    g.WaitForClock();
    std::vector<int> times;
    int n = 12;
    Run(&g, &p, periods[i] * n, NULL, 0, periods[i], &times);
    int off = 0;
    for (size_t k = 0; k < times.size(); ++k) if (times[k] % periods[i]) ++off;
    CHECK(static_cast<int>(times.size()) == n && off == 0 && g.playing(),
          "clock %d ms from power-on: %d notes on %d pulses, %d off", periods[i],
          static_cast<int>(times.size()), n, off);
  }
  // By hand under a running clock: from the next pulse.
  Generator g;
  g.Init();
  g.WaitForClock();
  Run(&g, &p, 2000, NULL, 0, 200);
  g.RequestPlayToggle();
  std::vector<int> times;
  Run(&g, &p, 2000, NULL, 0, 200, &times);
  CHECK(!g.playing() && times.empty(), "stopped by hand under a clock");
  for (int b = 1; b < 60; ++b) {
    p.clock_edge = false;
    NoteEvent e[kNumLanes];
    if (b == 50) g.RequestPlayToggle();
    g.Process(p, e);
    CHECK(!e[0].on, "started by hand mid-pulse: waits");
  }
  // Every start plays the loop from its first step.
  p.lock = 0.5f;
  Generator h;
  h.Init();
  h.WaitForClock();
  std::vector<float> a, b;
  h.RequestPlayToggle();
  Run(&h, &p, 3000, &a, 0);
  h.RequestPlayToggle();
  Run(&h, &p, 700, NULL, 0);
  h.RequestPlayToggle();
  Run(&h, &p, 3000, &b, 0);
  CHECK(a.size() > 4 && a == b, "a locked loop starts from the top each time");
}

// One note through a lane: ms above -20 dB of its loudest 5 ms, and the
// loudest 5 ms of its first 40 ms.
static void MeasureNote(int sound, float release, int gate, float* ms, float* attack) {
  static float buffer[kLaneBufferSize];
  static poly4::fm::Algorithms<6> algorithms;
  algorithms.Init();
  stmlib::Random::Seed(1);
  static Lane lane;
  lane.Init(buffer, &algorithms);
  LaneSoundParams p;
  memset(&p, 0, sizeof(p));
  p.volume = 0.5f;
  p.sound = sound;
  p.timbre = StepValue(0, 32);
  p.character = 0.45f;
  p.cutoff = 0.6f;
  p.attack = 0.0f;
  p.release = ReleaseValue(release);
  NoteEvent e;
  memset(&e, 0, sizeof(e));
  e.on = true;
  e.note = 48.0f;
  e.velocity = 1.0f;
  e.gate = gate;
  lane.NoteOn(e);
  std::vector<float> level;
  float sum = 0.0f;
  for (int b = 0; b < 1500; ++b) {
    poly4::StereoFrame out[poly4::kBlockSize];
    memset(out, 0, sizeof(out));
    lane.Render(p, out, poly4::kBlockSize);
    for (size_t n = 0; n < poly4::kBlockSize; ++n) {
      sum += out[n].l * out[n].l + out[n].r * out[n].r;
    }
    if (b % 5 == 4) {
      level.push_back(sqrtf(sum));
      sum = 0.0f;
    }
  }
  float peak = 0.0f;
  *attack = 0.0f;
  for (size_t i = 0; i < level.size(); ++i) {
    if (level[i] > peak) peak = level[i];
    if (i < 8 && level[i] > *attack) *attack = level[i];
  }
  int last = 0;
  for (size_t i = 0; i < level.size(); ++i) if (level[i] > 0.1f * peak) last = i + 1;
  *ms = 5.0f * last;
}

static void TestStabs() {
  const int sounds[] = { SOUND_STRINGS, SOUND_ORGAN, SOUND_CHOIR, SOUND_FM, SOUND_DX_BASS };
  for (int i = 0; i < 5; ++i) {
    float ms, peak, longer, peak_longer, short_gate, unused;
    MeasureNote(sounds[i], 0.15f, 800, &ms, &peak);
    CHECK(ms >= 40.0f && ms <= 180.0f, "sound %d: short release, long gate: a stab (%.0f ms)", i, ms);
    MeasureNote(sounds[i], 0.31f, 800, &longer, &peak_longer);
    CHECK(longer >= 800.0f, "sound %d: release over 0.3 s keeps the gate (%.0f ms)", i, longer);
    CHECK(peak > peak_longer, "sound %d: a stab hits harder (%.3f, %.3f)", i, peak, peak_longer);
    MeasureNote(sounds[i], 0.15f, 20, &short_gate, &unused);
    CHECK(short_gate < ms, "sound %d: a shorter gate still shortens it (%.0f ms)", i, short_gate);
  }
  // Turning RELEASE up through the zone only makes notes longer.
  float previous = 0.0f;
  for (float r = 0.03f; r < 0.34f; r += 0.02f) {
    float ms, peak;
    MeasureNote(SOUND_ORGAN, r, 800, &ms, &peak);
    CHECK(ms >= previous, "release %.2f s: %.0f ms, was %.0f", r, ms, previous);
    previous = ms;
  }
  // Per lane, from the panel's values: with one gate for all, only the lane
  // with a short RELEASE plays stabs.
  static State state;
  FactoryPreset(4, &state);
  state.lane[0][LANE_RELEASE] = ReleaseValue(0.15f);
  static CalibrationData calibration;
  calibration.pitch_offset = 66.67f;
  calibration.pitch_scale = -84.26f;
  static Controls controls;
  controls.Init(&calibration, &state);
  controls.BuildParams();
  CHECK(fabsf(controls.processor_params().lane[0].release - ReleaseValue(0.15f)) < 0.01f &&
        controls.processor_params().lane[1].release > ReleaseValue(0.3f),
        "RELEASE reaches its own lane only");
  // Factory basses that sounded at 33 Hz play an octave up.
  const int raised[] = { 1, 4, 5 };
  for (int i = 0; i < 3; ++i) {
    FactoryPreset(raised[i], &state);
    CHECK(static_cast<int>(state.lane[0][LANE_REGISTER] * kNumRegisters) == 1,
          "preset %d: bass register", raised[i] + 1);
  }
}

// Beta 11: a volume for each lane.
static double RenderVolume(int lane, float volume, float sends, float later,
                           double* tail) {
  static Processor processor;
  stmlib::Random::Seed(0x5eed1234u);
  processor.Init(delay_buffer, kDelayBytes, reverb_buffer, predelay_buffer,
                 chorus_buffer, lane_buffers);
  State s;
  DefaultState(&s);
  s.global[G_DELAY_WOW] = 0.0f;
  s.global[G_VOLUME] = 0.15f;   // well below the limiter, even at +6 dB
  for (int i = 0; i <= kNumLanes; ++i) {
    s.global[G_DELAY_SEND_1 + i] = s.global[G_REVERB_SEND_1 + i] = sends;
    s.global[G_CHORUS_SEND_1 + i] = sends;
  }
  for (int l = 0; l < kNumLanes; ++l) {
    s.lane[l][LANE_ATTACK] = 0.0f;
    s.lane[l][LANE_RELEASE] = ReleaseValue(0.4f);
  }
  s.global[G_LANE_VOLUME_1 + lane] = volume;
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  Controls c;
  c.Init(&cal, &s);
  c.SetDelayTime(250.0f, processor.max_delay());
  ShortFrame in[kBlockSize], out[kBlockSize];
  memset(in, 0, sizeof(in));
  double note = 0.0;
  *tail = 0.0;
  for (int b = 0; b < 1600; ++b) {
    if (b == 5) {
      // The volume may move while the lane is silent, just before its note.
      s.global[G_LANE_VOLUME_1 + lane] = later;
      c.BuildParams();
      c.SetDelayTime(250.0f, processor.max_delay());
    }
    if (b == 6) {
      NoteEvent e = { true, 60.0f, 1.0f, 0.0f, 200 };
      processor.NoteOn(lane, e);
    }
    processor.Process(c.processor_params(), in, out, kBlockSize, 0.45f);
    for (size_t n = 0; n < kBlockSize; ++n) {
      double e = static_cast<double>(out[n].l) * out[n].l +
          static_cast<double>(out[n].r) * out[n].r;
      if (b < 200) note += e; else if (b > 900) *tail += e;
    }
  }
  return note;
}

static void TestLaneVolumes() {
  // Each lane alone: silent, half, as it is, +6 dB; its echoes and reverb
  // follow. Moving one lane's volume leaves the others alone.
  for (int l = 0; l < kNumLanes; ++l) {
    double tail, tail_half, tail_off, tail_up, unused;
    double noon = RenderVolume(l, 0.5f, 1.0f, 0.5f, &tail);
    double half = RenderVolume(l, 0.25f, 1.0f, 0.25f, &tail_half);
    double up = RenderVolume(l, 1.0f, 1.0f, 1.0f, &tail_up);
    double off = RenderVolume(l, 0.0f, 1.0f, 0.0f, &tail_off);
    CHECK(noon > 1e4 && tail > 1e3, "lane %d plays (%.0f, tail %.0f)", l + 1, noon, tail);
    double db = 10.0 * log10(half / noon), db_up = 10.0 * log10(up / noon);
    double db_tail = 10.0 * log10(tail_half / tail), db_tail_up = 10.0 * log10(tail_up / tail);
    CHECK(fabs(db + 6.0) < 0.5 && fabs(db_up - 6.0) < 0.5,
          "lane %d: -6 / +6 dB (%.2f, %.2f)", l + 1, db, db_up);
    CHECK(fabs(db_tail + 6.0) < 1.0 && fabs(db_tail_up - 6.0) < 1.0,
          "lane %d: its effects follow (%.2f, %.2f)", l + 1, db_tail, db_tail_up);
    CHECK(off < 1.0 && tail_off < 1.0, "lane %d at 0: silent, dry and wet (%.0f, %.0f)",
          l + 1, off, tail_off);
    double dry = RenderVolume(l, 0.5f, 0.0f, 0.5f, &unused);
    double dry_half = RenderVolume(l, 0.25f, 0.0f, 0.25f, &unused);
    CHECK(fabs(10.0 * log10(dry_half / dry) + 6.0) < 0.5, "lane %d without sends too", l + 1);
    double late = RenderVolume(l, 1.0f, 1.0f, 0.0f, &unused);
    CHECK(late < 1.0, "lane %d turned down while silent: no blip (%.0f)", l + 1, late);
  }
  static Processor processor;
  processor.Init(delay_buffer, kDelayBytes, reverb_buffer, predelay_buffer,
                 chorus_buffer, lane_buffers);

  // Old saves. Beta 10 left the spare bytes 0: noon, exactly, and the rest
  // as it was.
  State s;
  DefaultState(&s);
  s.lane[2][LANE_RANGE] = 0.25f;
  Record r;
  PackRecord(s, &r);
  for (int l = 0; l < kNumLanes; ++l) r.lane[l][10] = 0;
  CHECK(r.version == 3 && sizeof(Record) == 104 && sizeof(Bank) == 840,
        "the saved layout is beta 10's");
  State t;
  DefaultState(&t);
  for (int l = 0; l < kNumLanes; ++l) t.global[G_LANE_VOLUME_1 + l] = 0.1f;
  bool ok = UnpackRecord(r, &t);
  for (int l = 0; l < kNumLanes; ++l) ok = ok && t.global[G_LANE_VOLUME_1 + l] == 0.5f;
  CHECK(ok && fabsf(t.lane[2][LANE_RANGE] - 0.25f) < 0.003f,
        "a beta 10 save: every lane at noon, the rest kept");
  // New ones: 0, noon and full come back exactly.
  const float volumes[kNumLanes] = { 0.0f, 0.5f, 1.0f, 0.3f };
  for (int l = 0; l < kNumLanes; ++l) s.global[G_LANE_VOLUME_1 + l] = volumes[l];
  PackRecord(s, &r);
  UnpackRecord(r, &t);
  CHECK(t.global[G_LANE_VOLUME_1] == 0.0f && t.global[G_LANE_VOLUME_2] == 0.5f &&
        t.global[G_LANE_VOLUME_3] == 1.0f && fabsf(t.global[G_LANE_VOLUME_4] - 0.3f) < 0.003f,
        "volumes survive a save");

  // The panel: buttons and knobs to the processor, a save, another preset,
  // and back.
  State p;
  Controls c;
  Ui ui;
  RawInputs raw;
  CalibrationData cal;
  BrowseRig(&p, &c, &ui, &raw, &cal);
  uint32_t now = 0;
  const bool up_[SWITCH_LAST] = { false, false, false };
  const bool mode[SWITCH_LAST] = { true, false, false };
  const bool load[SWITCH_LAST] = { false, true, false };
  const bool both[SWITCH_LAST] = { false, true, true };
  auto tick = [&](const bool* sw, int ms) {
    for (int i = 0; i < ms; ++i) {
      ui.Tick(now++, sw);
      c.Process(raw);
    }
  };
  tick(up_, 1500);
  for (int i = 0; i < 5; ++i) { tick(mode, 80); tick(up_, 60); }
  CHECK(p.screen == SCREEN_FX && p.fx_page == 3, "MODE to the master page");
  float master = p.global[G_VOLUME], width = p.global[G_WIDTH];
  tick(up_, 100);
  for (int b = 0; b < 300; ++b) {
    SetKnob(&raw, KNOB_POSITION, 0.5f - 0.5f * b / 299.0f);
    SetKnob(&raw, KNOB_SIZE, 0.5f + 0.5f * b / 299.0f);
    tick(up_, 1);
  }
  tick(up_, 200);
  CHECK(c.processor_params().lane[0].volume == 0.0f &&
        c.processor_params().lane[1].volume > 0.99f &&
        c.processor_params().lane[2].volume == 0.5f &&
        c.processor_params().lane[3].volume == 0.5f, "lanes 1 and 2 turned (%.2f %.2f)",
        c.processor_params().lane[0].volume, c.processor_params().lane[1].volume);
  CHECK(p.global[G_VOLUME] == master && p.global[G_WIDTH] == width, "the master stays");
  // LOAD held: the other three master knobs, and the lanes stay.
  float filter = p.global[G_MASTER_FILTER], tape = p.global[G_TAPE];
  tick(load, 100);
  for (int b = 0; b < 300; ++b) {
    SetKnob(&raw, KNOB_SIZE, 1.0f - b / 299.0f);
    SetKnob(&raw, KNOB_DENSITY, 0.5f - 0.5f * b / 299.0f);
    SetKnob(&raw, KNOB_TEXTURE, 0.5f + 0.5f * b / 299.0f);
    tick(load, 1);
  }
  tick(load, 200);
  tick(up_, 100);
  CHECK(p.screen == SCREEN_FX && p.fx_page == 3 && p.lane_index == 0,
        "letting go of LOAD stays on the page");
  CHECK(c.processor_params().master.width < 0.01f && c.processor_params().master.filter < 0.01f &&
        c.processor_params().master.tape > 0.99f && filter > 0.1f && tape < 0.9f,
        "LOAD + SIZE, DENSITY, TEXTURE: width, DJ filter, tape");
  CHECK(c.processor_params().lane[0].volume == 0.0f &&
        c.processor_params().lane[1].volume > 0.99f &&
        c.processor_params().lane[2].volume == 0.5f &&
        c.processor_params().lane[3].volume == 0.5f, "the lane volumes stay");
  PresetSlots slots;
  State scratch;
  slots.Init(NULL, &scratch);
  tick(both, 100);
  tick(up_, 100);
  CHECK(ui.TakeRequest() == UI_REQUEST_SAVE_PRESET, "FREEZE + LOAD: save");
  slots.Save(ui.request_slot(), &p);
  slots.Load(4, &p);
  tick(up_, 10);
  CHECK(c.processor_params().lane[0].volume == 0.5f &&
        c.processor_params().lane[1].volume == 0.5f, "a factory preset: noon");
  slots.Load(0, &p);
  tick(up_, 10);
  CHECK(c.processor_params().lane[0].volume == 0.0f &&
        c.processor_params().lane[1].volume > 0.99f, "the saved volumes are back");
}

// The steady level an effect returns for a sine at hz, over the level fed in.
static float EffectGain(int fx, float hz, float tone) {
  static uint8_t delay_buffer[96000];
  static int16_t reverb_buffer[poly4::kPlateBufferSize];
  static int16_t predelay_buffer[poly4::kPredelaySize];
  static float chorus_buffer[2 * poly4::kChorusBufferSize];
  static poly4::TapeDelay delay;
  static poly4::Chorus chorus;
  static poly4::PlateReverb reverb;
  delay.Init(delay_buffer, sizeof(delay_buffer));
  chorus.Init(chorus_buffer);
  reverb.Init(reverb_buffer, predelay_buffer);
  poly4::DelayParams d = { 8000.0f, 0.0f, 0.0f, 1.0f, tone, false, false };
  poly4::ChorusParams c = { 0.3f, 0.0f, tone, 0, 1.0f };
  poly4::ReverbParams r;
  r.decay = 0.3f;
  r.predelay = 0.0f;
  r.tone = tone;
  r.modulation = 0.0f;
  r.freeze = false;
  double in = 0.0, out = 0.0;
  int t = 0;
  for (int b = 0; b < 4000; ++b) {
    poly4::StereoFrame io[kBlockSize], wet[kBlockSize];
    for (size_t n = 0; n < kBlockSize; ++n, ++t) {
      io[n].l = io[n].r = 0.2f * sinf(6.2831853f * fmodf(hz * t / 32000.0f, 1.0f));
      if (b >= 2000) in += 2.0f * io[n].l * io[n].l;
    }
    if (fx == 0) delay.Process(d, io, kBlockSize);
    if (fx == 1) chorus.Process(c, io, kBlockSize);
    if (fx == 2) reverb.Process(r, io, wet, kBlockSize);
    const poly4::StereoFrame* w = fx == 2 ? wet : io;
    for (size_t n = 0; n < kBlockSize; ++n) {
      if (b >= 2000) out += w[n].l * w[n].l + w[n].r * w[n].r;
    }
  }
  return sqrtf(out / in);
}

static void TestLowCut() {
  const char* kEffect[3] = { "delay", "chorus", "reverb" };
  // One pole at 120 Hz: -8 dB at 50 Hz; two at 180 Hz: -22 dB. The reverb's
  // response to a sine is uneven, so it is averaged over a few.
  const float limit[3] = { 0.45f, 0.45f, 0.2f };
  for (int fx = 0; fx < 3; ++fx) {
    for (int i = 0; i < 2; ++i) {
      float tone = i ? 0.5f : 0.3f;
      float low = 0.0f, mid = 0.0f;
      for (int k = 0; k < 4; ++k) {
        low += EffectGain(fx, 44.0f + 4.0f * k, tone);
        mid += EffectGain(fx, 560.0f + 37.0f * k, tone);
      }
      CHECK(low < limit[fx] * mid, "%s, tone %.1f: 50 Hz kept out (%.3f of %.3f)",
            kEffect[fx], tone, low, mid);
      CHECK(mid > 0.5f, "%s, tone %.1f: the mids pass (%.3f)", kEffect[fx], tone, mid);
    }
  }
}

static void TestFmDc() {
  // The FM's warmest timbre: no DC, and nothing left in the pauses.
  static float buffer[kLaneBufferSize];
  static poly4::fm::Algorithms<6> algorithms;
  algorithms.Init();
  for (int seed = 1; seed <= 6; ++seed) {
    stmlib::Random::Seed(seed);
    static Lane lane;
    lane.Init(buffer, &algorithms);
    LaneSoundParams p;
    memset(&p, 0, sizeof(p));
    p.sound = SOUND_FM;
    p.volume = kLaneVolumeNoon;
    p.character = 0.5f;
    p.cutoff = 1.0f;
    p.release = ReleaseValue(0.5f);
    NoteEvent e;
    memset(&e, 0, sizeof(e));
    e.on = true;
    e.note = 72.0f;
    e.velocity = 1.0f;
    e.gate = 1000;
    lane.NoteOn(e);
    double sum = 0.0, square = 0.0;
    for (int b = 0; b < 900; ++b) {
      poly4::StereoFrame out[kBlockSize];
      memset(out, 0, sizeof(out));
      lane.Render(p, out, kBlockSize);
      if (b < 200) continue;
      for (size_t n = 0; n < kBlockSize; ++n) {
        sum += out[n].l;
        square += out[n].l * out[n].l;
      }
    }
    double count = 700.0 * kBlockSize;
    double dc = fabs(sum / count) / sqrt(square / count);
    CHECK(dc < 0.02, "FM, seed %d: DC %.4f of the level", seed, dc);
  }
}

// Beta 13: Rain's own DX7 banks as sounds 10 to 13, a 13-step sound knob.
// The loudest 100 ms of one note, dB.
static float VoiceLevel(int sound, int voice) {
  static float buffer[kLaneBufferSize];
  Lane lane;
  stmlib::Random::Seed(1);
  lane.Init(buffer, &algorithms);
  LaneSoundParams p;
  memset(&p, 0, sizeof(p));
  p.sound = sound;
  p.volume = 0.5f;
  p.timbre = (voice + 0.5f) / 32.0f;
  p.character = 0.5f;
  p.cutoff = 1.0f;
  p.release = 0.6f;
  std::vector<float> power;
  StereoFrame out[kBlockSize];
  for (int b = 0; b < 3230; ++b) {
    if (b == 30) {  // the lane has changed to this sound
      NoteEvent e = { true, 60.0f, 1.0f, 0.0f, 3000 };  // FM GROWTH takes 3 s
      lane.NoteOn(e);
    }
    memset(out, 0, sizeof(out));
    lane.Render(p, out, kBlockSize);
    float s = 0.0f;
    for (size_t n = 0; n < kBlockSize; ++n) s += out[n].l * out[n].l + out[n].r * out[n].r;
    power.push_back(s / kBlockSize);
  }
  float best = 0.0f;
  for (size_t i = 30; i + 100 <= power.size(); ++i) {
    float s = 0.0f;
    for (int k = 0; k < 100; ++k) s += power[i + k];
    if (s > best) best = s;
  }
  return 10.0f * log10f(best / 100.0f + 1e-12f);
}

static void TestRainBanks() {
  CHECK(SOUND_LAST == 13 && DxBankIndex(SOUND_LAST - 1) == kNumLaneBanks - 1,
        "13 sounds, each DX7 one with its bank");
  for (int a = 0; a < kNumLaneBanks; ++a) {
    for (int b = 0; b < a; ++b) {
      CHECK(memcmp(LaneBank(a), LaneBank(b), poly4::kDxBankSize) != 0,
            "banks %d and %d differ", a, b);
    }
  }
  // Every voice sounds, at about the level of its bank, and the banks at
  // about the level of the electric pianos.
  float reference = 0.0f;
  for (int v = 0; v < 32; v += 4) reference += VoiceLevel(SOUND_DX_EP, v) / 8.0f;
  for (int sound = SOUND_DX_PADS; sound < SOUND_LAST; ++sound) {
    float level[32], mean = 0.0f;
    for (int v = 0; v < 32; ++v) mean += (level[v] = VoiceLevel(sound, v)) / 32.0f;
    CHECK(fabsf(mean - reference) < 4.0f, "sound %d: level %.1f dB, the pianos %.1f",
          sound + 1, mean, reference);
    for (int v = 0; v < 32; ++v) {
      CHECK(fabsf(level[v] - mean) < 7.0f, "sound %d voice %d: %.1f dB, its bank %.1f",
            sound + 1, v + 1, level[v], mean);
    }
  }
}

static int LaneSound(const State& s, int l) {
  return static_cast<int>(s.lane[l][LANE_SOUND] * SOUND_LAST);
}

static void TestSoundSaves() {
  State s, t;
  DefaultState(&s);
  Record r;
  // Saves up to beta 12: 12 sounds on the knob, byte 11 zero, any position.
  bool same = true;
  for (int b = 0; b < 256; ++b) {
    PackRecord(s, &r);
    CHECK(b || (r.lane[0][11] == SOUND_LAST && sizeof(Record) == 104), "the save says 13 sounds");
    for (int l = 0; l < kNumLanes; ++l) {
      r.lane[l][LANE_SOUND] = b;
      r.lane[l][11] = 0;
    }
    int old = static_cast<int>(b / 255.0f * 12);
    if (old > 11) old = 11;
    same = same && UnpackRecord(r, &t);
    for (int l = 0; l < kNumLanes; ++l) same = same && LaneSound(t, l) == old;
  }
  CHECK(same, "a beta 12 save keeps every lane's sound");
  // New saves: each of the 13 comes back, again and again.
  for (int sound = 0; sound < SOUND_LAST; ++sound) {
    s.lane[1][LANE_SOUND] = StepValue(sound, SOUND_LAST);
    for (int i = 0; i < 3; ++i) {
      PackRecord(s, &r);
      UnpackRecord(r, &s);
    }
    CHECK(LaneSound(s, 1) == sound, "sound %d survives saves (%d)", sound + 1, LaneSound(s, 1) + 1);
  }

  // The panel: LOAD + BLEND fully right is sound 13, all lights red, then a
  // save, another preset, and back.
  State p;
  Controls c;
  Ui ui;
  RawInputs raw;
  CalibrationData cal;
  BrowseRig(&p, &c, &ui, &raw, &cal);
  p.screen = SCREEN_LANES;
  p.lane_index = 0;
  uint32_t now = 0;
  const bool up_[SWITCH_LAST] = { false, false, false };
  const bool load[SWITCH_LAST] = { false, true, false };
  const bool both[SWITCH_LAST] = { false, true, true };
  auto tick = [&](const bool* sw, int ms) {
    for (int i = 0; i < ms; ++i) {
      ui.Tick(now++, sw);
      c.Process(raw);
    }
  };
  tick(up_, 1500);
  tick(load, 100);
  LedFrame frame;
  uint32_t notes[kNumLanes] = { 0, 0, 0, 0 };
  int seen = 0;
  for (int b = 0; b <= 600; ++b) {
    float k = b < 300 ? 0.5f - 0.5f * b / 299.0f : (b - 300) / 299.0f;
    SetKnob(&raw, KNOB_BLEND, k > 1.0f ? 1.0f : k);
    tick(load, 2);
    if (b < 310) continue;
    int sound = c.processor_params().lane[0].sound;
    ui.Paint(now, notes, 0.0f, &frame);
    bool ok = true;
    for (int i = 0; i < 4; ++i) {
      bool on = sound == 12 || i == (sound & 3);
      ok = ok && (frame.red[i] > 0) == (on && sound >= 4) &&
          (frame.green[i] > 0) == (on && sound < 8);
    }
    if (ok) seen |= 1 << sound;
    else CHECK(false, "sound %d: its step light", sound + 1);
  }
  CHECK((seen & 0x1ffe) == 0x1ffe, "each step shows its own light (%x)", seen);
  tick(load, 50);
  tick(up_, 100);
  CHECK(c.processor_params().lane[0].sound == SOUND_DX_PIPES, "fully right: sound 13");
  PresetSlots slots;
  State scratch;
  slots.Init(NULL, &scratch);
  tick(both, 100);
  tick(up_, 100);
  CHECK(ui.TakeRequest() == UI_REQUEST_SAVE_PRESET, "FREEZE + LOAD: save");
  slots.Save(ui.request_slot(), &p);
  slots.Load(4, &p);
  tick(up_, 10);
  CHECK(c.processor_params().lane[0].sound != SOUND_DX_PIPES, "another preset, another sound");
  slots.Load(0, &p);
  tick(up_, 10);
  CHECK(c.processor_params().lane[0].sound == SOUND_DX_PIPES, "the saved sound 13 is back");
}

// Beta 14: RELEASE has room where notes turn from stabs into full notes, and
// older saves keep their times.
static void TestReleaseCurve() {
  float previous = 0.0f;
  for (int i = 0; i <= 1000; ++i) {
    float knob = i / 1000.0f;
    float s = ReleaseSeconds(knob);
    CHECK(s > previous, "RELEASE %.3f: longer than before it", knob);
    CHECK(fabsf(ReleaseValue(s) - knob) < 0.002f, "RELEASE %.3f: there and back", knob);
    previous = s;
  }
  CHECK(fabsf(ReleaseSeconds(0.0f) - 0.03f) < 0.0005f &&
        fabsf(ReleaseSeconds(1.0f) - 12.0f) < 0.1f, "still 30 ms to 12 s");
  CHECK(ReleaseValue(0.3f) - ReleaseValue(0.18f) > 0.27f, "room for the stab blend");

  State s, t;
  DefaultState(&s);
  Record r;
  for (int b = 0; b < 256; ++b) {
    PackRecord(s, &r);
    float expected = 0.03f * powf(400.0f, b / 255.0f);
    r.release_curve = 0;
    r.lane[1][LANE_RELEASE] = b;
    CHECK(UnpackRecord(r, &t), "a beta 13 save loads");
    CHECK(fabsf(ReleaseSeconds(t.lane[1][LANE_RELEASE]) / expected - 1.0f) < 0.01f,
          "a beta 13 save keeps its release (%.3f s, %.3f)",
          ReleaseSeconds(t.lane[1][LANE_RELEASE]), expected);
    // Saved again on beta 14, it is not converted twice.
    PackRecord(t, &r);
    UnpackRecord(r, &t);
    CHECK(r.release_curve == 1 &&
          fabsf(ReleaseSeconds(t.lane[1][LANE_RELEASE]) / expected - 1.0f) < 0.035f,
          "saved again: the same release");
  }
  // Factory presets play the times they are written with.
  FactoryPreset(4, &s);
  CHECK(fabsf(ReleaseSeconds(s.lane[0][LANE_RELEASE]) - 0.65f) < 0.01f, "factory release");
}

// A short note on lane 1 into one effect; from block 200 to 600, optionally, a
// held note on lane 2 (organ, no sends) or a tone at the audio input. out: the
// left channel.
enum LaterSound { LATER_NOTHING, LATER_LANE, LATER_INPUT };
static void RenderLevels(LaterSound later, float delay_mix, float reverb_mix,
                         float lane_volume, float* out_buffer, int blocks, float* duck) {
  static Processor processor;
  static uint8_t delay_buffer[kDelayBytes];
  static int16_t reverb_buffer[poly4::kPlateBufferSize];
  static int16_t predelay_buffer[poly4::kPredelaySize];
  static float chorus_buffer[2 * poly4::kChorusBufferSize];
  static float lane_buffers[kNumLanes * kLaneBufferSize];
  stmlib::Random::Seed(0x5eed1234u);
  processor.Init(delay_buffer, kDelayBytes, reverb_buffer, predelay_buffer,
                 chorus_buffer, lane_buffers);
  State s;
  DefaultState(&s);
  for (int l = 0; l < kNumLanes; ++l) {
    s.lane[l][LANE_SOUND] = StepValue(SOUND_ORGAN, SOUND_LAST);
    s.lane[l][LANE_ATTACK] = AttackValue(0.002f);
    s.lane[l][LANE_RELEASE] = ReleaseValue(0.35f);
  }
  s.global[G_DELAY_FEEDBACK] = 0.0f;
  s.global[G_DELAY_WOW] = 0.0f;
  s.global[G_REVERB_DECAY] = 0.9f;
  s.global[G_REVERB_MOD] = 0.0f;
  for (int i = 0; i <= kNumLanes; ++i) {
    s.global[G_DELAY_SEND_1 + i] = 0.0f;
    s.global[G_CHORUS_SEND_1 + i] = 0.0f;
    s.global[G_REVERB_SEND_1 + i] = 0.0f;
  }
  s.global[delay_mix > 0.0f ? G_DELAY_SEND_1 : G_REVERB_SEND_1] = 1.0f;
  s.global[G_DELAY_MIX] = delay_mix;
  s.global[G_CHORUS_MIX] = 0.0f;
  s.global[G_REVERB_MIX] = reverb_mix;
  s.global[G_LANE_VOLUME_1] = lane_volume;
  s.global[G_LANE_VOLUME_2] = 1.0f;
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  Controls controls;
  controls.Init(&cal, &s);
  controls.SetDelayTime(500.0f, processor.max_delay());
  ShortFrame in[kBlockSize], out[kBlockSize];
  float phase = 0.0f;
  for (int b = 0; b < blocks; ++b) {
    bool on = b >= 200 && b < 600;
    for (int l = 0; l < 2; ++l) {
      int start = l ? 200 : 0, stop = l ? 600 : 100;
      if (l && later != LATER_LANE) continue;
      if (b != start && b != stop) continue;
      NoteEvent e = { b == start, 60.0f + 7.0f * l, 1.0f, 0.0f, 60 };
      processor.NoteOn(l, e);
    }
    for (size_t n = 0; n < kBlockSize; ++n) {
      phase += 440.0f / 32000.0f;
      if (phase >= 1.0f) phase -= 1.0f;
      float x = on && later == LATER_INPUT ? sinf(6.2831853f * phase) * 8000.0f : 0.0f;
      in[n].l = in[n].r = static_cast<short>(x);
    }
    processor.Process(controls.processor_params(), in, out, kBlockSize, 0.45f);
    duck[b] = processor.reverb_duck();
    for (size_t n = 0; n < kBlockSize; ++n) {
      out_buffer[b * kBlockSize + n] = 0.5f * (out[n].l + out[n].r);
    }
  }
}

static double WetDb(const float* wet, const float* dry, int from, int to) {
  double sum = 1e-9;
  for (int i = from * kBlockSize; i < to * static_cast<int>(kBlockSize); ++i) {
    double d = wet[i] - dry[i];
    sum += d * d;
  }
  return 10.0 * log10(sum);
}

static void TestEchoLevelAndDuck() {
  const int kBlocks = 1400;
  static float a[kBlocks * kBlockSize], b[kBlocks * kBlockSize];
  static float silence[kBlocks * kBlockSize];
  static float duck[kBlocks];
  // One echo (0.5 s, no feedback) at full send and BLEND: about as loud as
  // the note it repeats (-1 dB; beta 14: -7), at every lane volume (nothing in the delay limits it).
  double ratio[2];
  for (int i = 0; i < 2; ++i) {
    float volume = i ? 0.5f : 0.25f;
    RenderLevels(LATER_NOTHING, 1.0f, 0.0f, volume, a, kBlocks, duck);
    RenderLevels(LATER_NOTHING, 0.0f, 0.0f, volume, b, kBlocks, duck);
    ratio[i] = WetDb(a, b, 0, kBlocks) - WetDb(b, silence, 0, kBlocks);
  }
  CHECK(fabs(ratio[1]) < 2.0, "an echo at full is about as loud as its note (%.1f dB)",
        ratio[1]);
  CHECK(fabs(ratio[0] - ratio[1]) < 0.5, "at any lane volume (%.1f, %.1f dB)", ratio[0], ratio[1]);

  // The reverb tail of lane 1's note, alone, under a held note, and after it.
  double tail[3], after[3];
  float low[3], high[3];
  for (int i = 0; i < 3; ++i) {
    LaterSound later = static_cast<LaterSound>(i);
    RenderLevels(later, 0.0f, 0.0f, 0.5f, b, kBlocks, duck);
    RenderLevels(later, 0.0f, 0.7f, 0.5f, a, kBlocks, duck);
    tail[i] = WetDb(a, b, 400, 600);
    after[i] = WetDb(a, b, 1200, kBlocks);
    low[i] = duck[kBlocks - 1];
    high[i] = duck[599];
  }
  CHECK(high[LATER_LANE] > 0.8f && low[LATER_LANE] < 0.1f, "a note ducks, then lets go (%.2f %.2f)",
        high[LATER_LANE], low[LATER_LANE]);
  CHECK(tail[1] - tail[0] < -5.0 && tail[1] - tail[0] > -9.0,
        "the reverb steps back under a note (%.1f dB)", tail[1] - tail[0]);
  CHECK(fabs(after[1] - after[0]) < 1.0, "and comes back after it (%.1f dB)", after[1] - after[0]);
  CHECK(fabs(tail[2] - tail[0]) < 0.3, "the audio input leaves it alone (%.1f dB)",
        tail[2] - tail[0]);
}

// The echo time with a clock at TRIG, through the panel, the generator and the
// controls as rain.cc wires them. jitter in ms; the clock stops at stop_at.
struct EchoTime { float last, min; int changes; bool external; };
static EchoTime ClockedEcho(int preset, int delay_note, float period, float jitter,
                            int blocks, int stop_at) {
  State s;
  DefaultState(&s);
  FactoryPreset(preset, &s);
  if (delay_note >= 0) s.global[G_DELAY_TIME] = StepValue(delay_note, kNumDelayNotes);
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  static Controls c;
  static Generator g;
  c.Init(&cal, &s);
  g.Init(1);
  g.WaitForClock();
  RawInputs raw;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) raw.adc[i] = 0.505f;
  raw.freeze_gate = false;
  EchoTime r = { 0.0f, 1e9f, 0, false };
  uint32_t rng = 1;
  float next = 100.0f, edge = 100.0f;
  for (int b = 0; b < blocks; ++b) {
    if (b > edge + 5.0f) {
      next += period;
      rng = rng * 1664525u + 1013904223u;
      edge = next + jitter * (static_cast<float>(rng >> 16) / 32768.0f - 1.0f);
    }
    raw.trigger_gate = b >= edge && b < stop_at;
    c.Process(raw);
    NoteEvent events[kNumLanes];
    g.Process(c.generator_params(), events);
    c.set_external_clock(g.external());
    c.SetDelayTime(g.tick_ms(), 31990.0f);
    float ms = c.processor_params().delay.time / 32.0f;
    if (b > 2000) {
      if (fabsf(ms - r.last) > 0.01f) ++r.changes;
      if (ms < r.min) r.min = ms;
    }
    r.last = ms;
    r.external = g.external();
  }
  return r;
}

static void TestClockedEchoTime() {
  // 24 PPQN at 120 bpm, 16ths, 8ths: every preset keeps echoes.
  const float periods[3] = { 20.8333f, 125.0f, 250.0f };
  for (int p = 0; p < kNumSlots; ++p) {
    for (int i = 0; i < 3; ++i) {
      EchoTime r = ClockedEcho(p, -1, periods[i], 0.0f, 5000, 1 << 30);
      CHECK(r.external && r.min > 100.0f && r.last < 1000.0f,
            "preset %d, %.0f ms clock: echoes at %.0f ms", p + 1, periods[i], r.min);
    }
  }
  // Longer notes stay longer, up to the delay line's 1 s, and the echo is a
  // power of two away from the clock's own note.
  float previous = 0.0f;
  for (int n = 0; n < 8; ++n) {
    float ms = ClockedEcho(5, n, 125.0f, 0.0f, 4000, 1 << 30).last;
    CHECK(ms > previous, "delay time %d: %.0f ms after %.0f", n, ms, previous);
    previous = ms;
  }
  // A jittery clock leaves the heads alone.
  EchoTime j = ClockedEcho(5, 5, 125.0f, 1.0f, 20000, 1 << 30);
  CHECK(j.changes <= 6, "1 ms of jitter: %d time changes in 18 s", j.changes);
  // The clock stops: the echoes keep their time.
  EchoTime before = ClockedEcho(5, 5, 125.0f, 0.0f, 3000, 3000);
  EchoTime after = ClockedEcho(5, 5, 125.0f, 0.0f, 6000, 3000);
  CHECK(!after.external && fabsf(after.last - before.last) < 0.02f * before.last,
        "clock stopped: %.0f ms, was %.0f", after.last, before.last);
}

// Beta 18: the outputs, stereo or dry on OUT L and effects on OUT R.
struct OutputsRender {
  std::vector<short> l, r;
};

// Preset n with the whole path. outputs follows from..to at block 1000.
static OutputsRender RenderOutputs(int n, float from, float to, float mix,
                                   float width, float volume, bool input,
                                   int back = 1 << 30) {
  static Processor processor;
  stmlib::Random::Seed(0x5eed1234u);
  processor.Init(delay_buffer, kDelayBytes, reverb_buffer, predelay_buffer,
                 chorus_buffer, lane_buffers);
  State s;
  DefaultState(&s);
  FactoryPreset(n, &s);
  s.global[G_GLOBAL_MIX] = mix;
  s.global[G_WIDTH] = width;
  s.global[G_VOLUME] = volume;
  s.global[G_TAPE] = 0.0f;   // its hiss differs per side
  s.global[G_OUTPUTS] = from;
  CalibrationData cal;
  cal.pitch_offset = 66.67f;
  cal.pitch_scale = -84.26f;
  for (int i = 0; i < clouds::ADC_CHANNEL_LAST; ++i) cal.offset[i] = 0.505f;
  Controls c;
  c.Init(&cal, &s);
  Generator generator;
  generator.Init(PresetSeed(n));
  ShortFrame in[kBlockSize], out[kBlockSize];
  OutputsRender o;
  int t = 0;
  for (int b = 0; b < 4000; ++b) {
    if (b == 1000) s.global[G_OUTPUTS] = to;
    if (b == back) s.global[G_OUTPUTS] = from;
    c.set_root(static_cast<float>(kRootAtNoon));
    c.BuildParams();
    NoteEvent events[kNumLanes];
    generator.Process(c.generator_params(), events);
    for (int l = 0; l < kNumLanes; ++l) {
      if (events[l].on && !input) processor.NoteOn(l, events[l]);
    }
    c.SetDelayTime(generator.tick_ms(), processor.max_delay());
    for (size_t i = 0; i < kBlockSize; ++i, ++t) {
      in[i].l = input ? static_cast<short>(6000.0f * sinf(6.2831853f * (t % 320) / 320.0f * 5.0f)) : 0;
      in[i].r = 0;
    }
    processor.Process(c.processor_params(), in, out, kBlockSize, 0.45f);
    for (size_t i = 0; i < kBlockSize; ++i) {
      o.l.push_back(out[i].l);
      o.r.push_back(out[i].r);
    }
  }
  return o;
}

static double Power(const std::vector<short>& x, size_t from = 32000) {
  double e = 0.0;
  for (size_t i = from; i < x.size(); ++i) e += static_cast<double>(x[i]) * x[i];
  return e / (x.size() - from);
}

static int MaxStep(const std::vector<short>& x, size_t from, size_t to) {
  int m = 0;
  for (size_t i = from; i < to; ++i) m = std::max(m, abs(x[i] - x[i - 1]));
  return m;
}

static void TestOutputs() {
  for (int n = 0; n < kNumPresets; ++n) {
    OutputsRender stereo = RenderOutputs(n, 0.0f, 0.0f, 1.0f, 0.5f, 0.5f, false);
    OutputsRender split = RenderOutputs(n, 1.0f, 1.0f, 1.0f, 0.5f, 0.5f, false);
    OutputsRender no_fx = RenderOutputs(n, 1.0f, 1.0f, 0.0f, 0.5f, 0.5f, false);
    OutputsRender dry = RenderOutputs(n, 0.0f, 0.0f, 0.0f, 0.5f, 0.5f, false);
    CHECK(Power(split.l) > 100.0 && Power(split.r) > 20.0,
          "preset %d: both outs play (%.0f, %.0f)", n + 1, Power(split.l), Power(split.r));
    int leak = 0;   // the last bit may round differently
    for (size_t i = 1000; i < split.l.size(); ++i) {
      leak = std::max(leak, abs(split.l[i] - no_fx.l[i]));
    }
    CHECK(leak <= 1, "preset %d: no effects in OUT L (%d)", n + 1, leak);
    CHECK(Power(no_fx.r) == 0.0, "preset %d: BLEND at 0 silences OUT R", n + 1);
    // OUT L is the dry lanes, both sides summed; OUT R holds no dry sound
    // (its only content goes with BLEND, above).
    int off = 0;
    for (size_t i = 32000; i < dry.l.size(); ++i) {
      off = std::max(off, abs(2 * split.l[i] - dry.l[i] - dry.r[i]));
    }
    CHECK(off <= 4, "preset %d: OUT L is the dry mix in mono (off by %d)", n + 1, off);
    // Dry and effects keep their stereo balance, within 2 dB.
    std::vector<short> wet;
    for (size_t i = 0; i < dry.l.size(); ++i) {
      wet.push_back(stereo.l[i] - dry.l[i]);
      wet.push_back(stereo.r[i] - dry.r[i]);
    }
    double db = 10.0 * log10(Power(split.r) / Power(wet, 64000)) -
        10.0 * log10(2.0 * Power(split.l) / (Power(dry.l) + Power(dry.r)));
    CHECK(fabs(db) < 2.0, "preset %d: effects against dry as in stereo (%.1f dB)", n + 1, db);
    // WIDTH changes neither out.
    OutputsRender narrow = RenderOutputs(n, 1.0f, 1.0f, 1.0f, 0.0f, 0.5f, false);
    CHECK(narrow.l == split.l && narrow.r == split.r, "preset %d: WIDTH is off in split", n + 1);
  }
  // The audio input: dry in OUT L only, whichever jack it came in.
  OutputsRender input = RenderOutputs(0, 1.0f, 1.0f, 0.0f, 0.5f, 0.5f, true);
  CHECK(Power(input.l) > 1e4 && Power(input.r) == 0.0, "the input is in OUT L only");
  // Switching while it plays, there and back: no click, and the stereo that
  // comes back is exactly the stereo that left.
  OutputsRender still = RenderOutputs(3, 0.0f, 0.0f, 1.0f, 0.5f, 0.5f, false);
  OutputsRender moved = RenderOutputs(3, 0.0f, 1.0f, 1.0f, 0.5f, 0.5f, false, 2000);
  int usual = std::max(MaxStep(still.l, 1, still.l.size()), MaxStep(still.r, 1, still.r.size()));
  int there = std::max(MaxStep(moved.l, 31900, 33000), MaxStep(moved.r, 31900, 33000));
  int back = std::max(MaxStep(moved.l, 63900, 65000), MaxStep(moved.r, 63900, 65000));
  CHECK(there <= usual && back <= usual, "no click when switching (%d, %d; usual %d)",
        there, back, usual);
  bool same = true;
  for (size_t i = 66000; i < still.l.size(); ++i) {
    same = same && still.l[i] == moved.l[i] && still.r[i] == moved.r[i];
  }
  CHECK(same, "back to stereo: as if it had never been split");

  // The limiter: loud effects do not dip the dry out, and both stay under
  // the ceiling.
  Master master;
  MasterParams mp = { 0.5f, 0.5f, 0.5f, 0.0f };
  for (int mode = 0; mode < 2; ++mode) {
    master.Init();
    float l_peak = 0.0f, r_peak = 0.0f;
    for (int b = 0; b < 200; ++b) {
      StereoFrame io[kBlockSize];
      for (size_t i = 0; i < kBlockSize; ++i) {
        float x = sinf(6.2831853f * i / 32.0f);
        io[i].l = 0.3f * x;
        io[i].r = 2.0f * x;
      }
      master.Process(mp, io, kBlockSize, mode ? 1.0f : 0.0f);
      for (size_t i = 0; b > 50 && i < kBlockSize; ++i) {
        l_peak = std::max(l_peak, fabsf(io[i].l));
        r_peak = std::max(r_peak, fabsf(io[i].r));
      }
    }
    CHECK(r_peak < 0.9f && (mode ? fabsf(l_peak - 0.3f) < 0.001f : l_peak < 0.15f),
          "limiter, %s: %.3f %.3f", mode ? "split" : "stereo", l_peak, r_peak);
  }

  // Saves: beta 17 left the byte 0, stereo; the rest of the layout is the
  // same. Every factory preset is stereo.
  State s, t;
  DefaultState(&s);
  s.global[G_OUTPUTS] = 1.0f;
  Record r;
  PackRecord(s, &r);
  CHECK(UnpackRecord(r, &t) && t.global[G_OUTPUTS] == 1.0f, "split survives a save");
  reinterpret_cast<uint8_t*>(&r)[7] = 0;
  CHECK(UnpackRecord(r, &t) && t.global[G_OUTPUTS] == 0.0f &&
        t.global[G_GLOBAL_MIX] == s.global[G_GLOBAL_MIX] && r.version == 3 &&
        sizeof(Record) == 104, "a beta 17 save: stereo");
  for (int n = 0; n < kNumPresets; ++n) {
    FactoryPreset(n, &s);
    CHECK(s.global[G_OUTPUTS] == 0.0f, "factory preset %d: stereo", n + 1);
  }

  // The panel: MODE to the master page, LOAD + BLEND, a save, another
  // preset, and back.
  State p;
  Controls c;
  Ui ui;
  RawInputs raw;
  CalibrationData cal;
  BrowseRig(&p, &c, &ui, &raw, &cal);
  uint32_t now = 0;
  const bool up[SWITCH_LAST] = { false, false, false };
  const bool mode[SWITCH_LAST] = { true, false, false };
  const bool load[SWITCH_LAST] = { false, true, false };
  const bool both[SWITCH_LAST] = { false, true, true };
  const uint32_t notes[kNumLanes] = { 0, 0, 0, 0 };
  LedFrame f;
  auto tick = [&](const bool* sw, int ms) {
    for (int i = 0; i < ms; ++i) {
      ui.Tick(now++, sw);
      c.Process(raw);
    }
  };
  auto turn = [&](const bool* sw, float from, float to) {
    for (int b = 0; b < 200; ++b) {
      SetKnob(&raw, KNOB_BLEND, from + (to - from) * b / 199.0f);
      tick(sw, 1);
    }
    tick(sw, 150);
  };
  tick(up, 1500);
  for (int i = 0; i < 5; ++i) { tick(mode, 80); tick(up, 60); }
  turn(up, 0.5f, 1.0f);
  float mix = p.global[G_GLOBAL_MIX];
  CHECK(mix > 0.99f && !c.processor_params().split_outputs,
        "BLEND alone: dry/wet, the outputs stay stereo");
  tick(load, 100);
  ui.Paint(now, notes, 0.3f, &f);
  CHECK(f.red[0] == 0 && f.red[1] == 0 && f.green[0] > 0 && f.green[3] > f.green[0],
        "stereo: lights 1-3 glow green, 4 is on");
  // Fully right already: a small turn is enough.
  turn(load, 1.0f, 0.93f);
  CHECK(c.processor_params().split_outputs, "LOAD + BLEND in the right half: split");
  ui.Paint(now, notes, 0.3f, &f);
  CHECK(f.red[0] > 0 && f.green[0] > 0 && f.red[1] > 0 && f.green[1] > 0 &&
        f.red[2] == 0 && f.red[3] == 0 && f.green[3] > 0, "split: lights 1 and 2 orange");
  turn(load, 0.93f, 0.5f);
  CHECK(c.processor_params().split_outputs, "around noon it stays as it was");
  turn(load, 0.5f, 0.4f);
  CHECK(!c.processor_params().split_outputs, "left half: stereo");
  turn(load, 0.4f, 0.7f);
  tick(up, 200);
  CHECK(c.processor_params().split_outputs && p.screen == SCREEN_FX && p.fx_page == 3 &&
        p.global[G_GLOBAL_MIX] == mix, "split; the dry/wet has not moved");
  turn(up, 0.7f, 0.0f);
  CHECK(c.processor_params().split_outputs && p.global[G_GLOBAL_MIX] < 0.01f,
        "BLEND alone: the effects level again");
  PresetSlots slots;
  State scratch;
  slots.Init(NULL, &scratch);
  tick(both, 100);
  tick(up, 100);
  CHECK(ui.TakeRequest() == UI_REQUEST_SAVE_PRESET, "FREEZE + LOAD: save");
  slots.Save(ui.request_slot(), &p);
  slots.Load(4, &p);
  c.ReanchorKnobs();
  tick(up, 10);
  CHECK(!c.processor_params().split_outputs, "a factory preset: stereo");
  slots.Load(0, &p);
  c.ReanchorKnobs();
  tick(up, 10);
  CHECK(c.processor_params().split_outputs, "the saved slot: split again");
}

// Beta 20: SCALE steps 13-16, moving harmonies.
struct PartNote { int ms; int note; float velocity; int gate; };

static void RunParts(GeneratorParams* p, int blocks, uint32_t seed,
                     std::vector<PartNote>* out, int clock_ms = 0) {
  Generator g;
  g.Init(seed);
  if (clock_ms == 0) {
    g.WaitForClock();        // as on the module: MODE + LOAD starts it
    g.RequestPlayToggle();
  }
  for (int b = 0; b < blocks; ++b) {
    p->clock_edge = clock_ms > 0 && (b % clock_ms) == 0;
    NoteEvent e[kNumLanes];
    g.Process(*p, e);
    for (int l = 0; l < kNumLanes; ++l) {
      if (!e[l].on) continue;
      PartNote n = { b, static_cast<int>(e[l].note), e[l].velocity,
                     static_cast<int>(e[l].gate) };
      out[l].push_back(n);
    }
  }
}

static bool InLydian(int semitones, int shift) {
  int pc = ((semitones - shift) % 12 + 12) % 12;
  return pc == 0 || pc == 2 || pc == 4 || pc == 6 || pc == 7 || pc == 9 || pc == 11;
}

static void TestHarmony() {
  // The chords.
  bool rising = true, in_key = true;
  int met = 0;
  for (int s = kNumPlainScales; s < kNumScales; ++s) {
    for (uint32_t tick = 0; tick < 1024; ++tick) {
      Chord c;
      ChordAt(s, tick, &c);
      for (int i = 0; i < kChordNotes; ++i) {
        if (i && c.note[i] <= c.note[i - 1]) rising = false;
        if (!InLydian(c.note[i], c.shift)) in_key = false;
      }
      if (static_cast<int>(tick) < c.start || static_cast<int>(tick) >= c.start + c.length) rising = false;
      if (c.note[5] - c.note[0] > 24) rising = false;
      if (c.shift) ++met;
    }
  }
  CHECK(rising, "six rising notes in each chord, at most two octaves");
  CHECK(in_key, "every chord is in Lydian");
  CHECK(met == 2 * 48, "the climax is a tone up (%d ticks)", met);
  Chord c;
  ChordAt(12, 0, &c);
  const int8_t verse[6] = { 0, 4, 7, 9, 14, 18 };   // C E G A D F#
  CHECK(memcmp(c.note, verse, 6) == 0, "verse opens on C+D, F# on top");
  ChordAt(14, 16 * 16, &c);
  CHECK(c.note[0] == -1 && c.shift == 2, "climax opens on Bm+A");
  ChordAt(14, 16 * 19, &c);
  CHECK(c.note[0] == -1 && c.shift == 0, "and closes on Bm+D, back home");

  // Parts by rate.
  int rates[4] = { 11, 3, 8, 6 };
  CHECK(LanePart(0, rates) == PART_BASS && LanePart(1, rates) == PART_PAD &&
        LanePart(2, rates) == PART_ARP && LanePart(3, rates) == PART_LEAD, "parts by rate");
  rates[1] = rates[2] = rates[3] = 6;
  CHECK(LanePart(1, rates) == PART_ARP && LanePart(2, rates) == PART_LEAD &&
        LanePart(3, rates) == PART_PAD, "equal rates: in lane order");

  // The notes, on a 250 ms clock (8ths at 120 BPM).
  GeneratorParams p = BaseParams();
  int rate[4] = { 6, 8, 6, 3 };
  for (int l = 0; l < kNumLanes; ++l) {
    p.lane[l].density = 1.0f;
    p.lane[l].rate = rate[l];
  }
  p.gate = 1.0f;
  for (int s = kNumPlainScales; s < kNumScales; ++s) {
    p.scale = s;
    std::vector<PartNote> n[kNumLanes];
    RunParts(&p, 134000, 77, n, 250);
    bool key = true, held = true, top = true, loud = true, rub = true, beat = true;
    bool moved = false;
    // Notes start on the first clock edge the generator counts.
    for (int l = 0; l < kNumLanes; ++l) {
      CHECK(n[l].size() > 50, "scale %d lane %d plays (%d)", s + 1, l + 1,
            static_cast<int>(n[l].size()));
      for (size_t i = 0; i < n[l].size(); ++i) {
        // The chord at that time; the first two seconds lock on to the clock.
        const PartNote& x = n[l][i];
        if (x.ms < 2000) continue;
        int offset = 0;
        static int s_offset;
        if (l == 1 && !moved) {
          // Anchor: the generator's tick count lags the clock by a constant.
          s_offset = -1;
          for (int o = 0; o < 32 && s_offset < 0; ++o) {
            bool all = true;
            for (size_t j = i; j < n[1].size() && j < i + 200; ++j) {
              Chord d;
              ChordAt(s, (n[1][j].ms + 2) / 250 + o, &d);
              bool in = false;
              for (int k = 0; k < 6; ++k) in = in || n[1][j].note == 60 + d.note[k];
              all = all && in;
            }
            if (all) s_offset = o;
          }
          moved = true;
          CHECK(s_offset >= 0, "scale %d: the arpeggio plays the chords' notes", s + 1);
        }
        if (l != 1) continue;
        offset = s_offset;
        Chord d;
        int tick = (x.ms + 2) / 250 + offset;
        ChordAt(s, tick, &d);
        int half = ((x.ms + 2) % 250) >= 120 ? 1 : 0;
        int index = (tick - d.start) * 2 + half;
        if (x.note != 60 + d.note[5 - index % 6]) top = false;
        if ((index % 6 == 0) != (x.velocity > 0.9f)) loud = false;
        // The other lanes near this moment.
        for (int m = 0; m < kNumLanes; ++m) {
          if (m == 1) continue;
          for (size_t j = 0; j < n[m].size(); ++j) {
            if (abs(n[m][j].ms - x.ms) > 3) continue;
            int o = n[m][j].note - 60;
            if (!InLydian(o, d.shift)) key = false;
            int over = ((o - d.note[0]) % 12 + 12) % 12;
            if (m == 2 && (over == 6 || over == 1)) rub = false;
            bool in = false;
            for (int k = 0; k < 6; ++k) in = in || (o - d.note[k]) % 12 == 0;
            if (m == 2 && (tick & 1) == 0 && !half && !in) beat = false;
            // (MACHINE: the bass runs a tick behind.)
            if (m != 2 && !in && !(s == 15 && m == 0)) beat = false;
            int ticks_left = d.start + d.length - tick;
            if (n[m][j].gate > ticks_left * 250 + 5) held = false;
          }
        }
      }
    }
    CHECK(top, "scale %d: top note first, down the chord from each chord's start", s + 1);
    CHECK(loud, "scale %d: the top note is the loudest", s + 1);
    CHECK(key, "scale %d: every note in key", s + 1);
    CHECK(rub, "scale %d: no lead tritone or semitone over the bass", s + 1);
    CHECK(beat, "scale %d: chord notes on the beat, and always in bass and pad", s + 1);
    CHECK(held, "scale %d: no note held into the next chord", s + 1);
  }

  // MACHINE: the bass a tick after the chord, on its root.
  p.scale = 15;
  p.lane[0].rate = 1;   // one step a bar
  p.lane[0].range = 0.0f;
  p.tempo = 0.5f;
  std::vector<PartNote> n[kNumLanes];
  RunParts(&p, 60000, 5, n);
  float tick = 30000.0f / (30.0f * sqrtf(6.0f));
  bool late = n[0].size() > 10;
  for (size_t i = 0; i < n[0].size(); ++i) {
    Chord d;
    ChordAt(15, static_cast<uint32_t>(8 * i), &d);
    if (fabsf(n[0][i].ms - (8.0f * i + 1.0f) * tick) > 4.0f) late = false;
    if (n[0][i].note != 60 + d.note[0]) late = false;
  }
  CHECK(late, "machine: the bass comes in an 8th after the chord, on its root");

  // The bass marks every chord, however low its density; lanes off stay off.
  p = BaseParams();
  p.scale = 12;
  p.lane[0].density = 0.05f;
  p.lane[0].rate = 6;
  std::vector<PartNote> q[kNumLanes];
  RunParts(&p, 64000, 5, q);
  CHECK(q[0].size() >= 64000 / (16 * tick) - 1, "the bass plays every chord (%d)",
        static_cast<int>(q[0].size()));
  CHECK(q[1].empty() && q[2].empty() && q[3].empty(), "lanes off stay off");

  // STEPS past noon: triad A alone.
  p.lane[1].density = p.lane[2].density = 1.0f;
  p.lane[1].rate = 8;
  p.steps = 0.7f;
  std::vector<PartNote> t[kNumLanes];
  RunParts(&p, 20000, 5, t);
  bool plain = true;
  for (size_t i = 0; i < t[1].size(); ++i) {
    Chord d;
    ChordAt(12, static_cast<uint32_t>((t[1][i].ms + 3) / tick), &d);
    int o = t[1][i].note - 60;
    plain = plain && (o == d.note[0] || o == d.note[1] || o == d.note[2]);
  }
  CHECK(plain, "STEPS past noon: one plain triad at a time");

  // Saves: an older slot keeps its scale, a new one its progression.
  State s, u;
  DefaultState(&s);
  Record r;
  bool same = true;
  for (int b = 0; b < 256; ++b) {
    PackRecord(s, &r);
    r.global[G_SCALE] = b;
    r.global[47] = 0;
    int old = static_cast<int>(b / 255.0f * 12);
    if (old > 11) old = 11;
    same = same && UnpackRecord(r, &u) &&
        static_cast<int>(u.global[G_SCALE] * kNumScales) == old;
  }
  CHECK(same, "a beta 19 save keeps its scale");
  for (int i = 0; i < kNumScales; ++i) {
    s.global[G_SCALE] = StepValue(i, kNumScales);
    for (int k = 0; k < 3; ++k) { PackRecord(s, &r); UnpackRecord(r, &s); }
    CHECK(static_cast<int>(s.global[G_SCALE] * kNumScales) == i, "scale %d survives saves", i + 1);
  }

  // The panel: red screen, POSITION, the step lights.
  State v;
  Controls k;
  Ui ui;
  RawInputs raw;
  CalibrationData cal;
  BrowseRig(&v, &k, &ui, &raw, &cal);
  v.screen = SCREEN_GENERATOR;
  uint32_t now = 0;
  const bool up[SWITCH_LAST] = { false, false, false };
  LedFrame f;
  uint32_t at[kNumLanes] = { 0, 0, 0, 0 };
  int seen = 0;
  for (int b = -900; b <= 600; ++b) {
    float x = b < -500 ? 0.5f : b < 0 ? -b / 1000.0f : b / 590.0f;
    SetKnob(&raw, KNOB_POSITION, x > 1.0f ? 1.0f : x);
    for (int i = 0; i < 2; ++i) { ui.Tick(now++, up); k.Process(raw); }
    if (b < 10) continue;
    int scale = k.generator_params().scale;
    ui.Paint(now, at, 0.0f, &f);
    bool ok = true;
    for (int i = 0; i < 4; ++i) {
      bool red = scale >= 12 ? i != scale - 12 : (i == (scale & 3) && scale >= 4);
      bool green = scale >= 12 ? i == scale - 12 : (i == (scale & 3) && scale < 8);
      ok = ok && (f.red[i] > 0) == red && (f.green[i] > 0) == green;
    }
    if (ok) seen |= 1 << scale;
    else CHECK(false, "scale %d: its step light", scale + 1);
  }
  CHECK((seen & 0xfffe) == 0xfffe, "each scale step shows its own light (%x)", seen);
}

int main() {
  TestScales();
  TestGeneratorClock();
  TestNotes();
  TestLock();
  TestJitter();
  TestRecord();
  TestLane();
  TestGovernor();
  TestDelaySends();
  TestEffectSends();
  TestControls();
  TestUi();
  TestSendLights();
  TestPresets();
  TestPresetSlots();
  TestBrowse();
  TestPresetChange();
  TestSendMatrix();
  TestInputMeter();
  TestContactGaps();
  TestModeHold();
  TestPressLight();
  TestPowerOnHolds();
  TestTape();
  TestPlayStop();
  TestPlayClock();
  TestStabs();
  TestLaneVolumes();
  TestLowCut();
  TestFmDc();
  TestRainBanks();
  TestSoundSaves();
  TestReleaseCurve();
  TestEchoLevelAndDuck();
  TestClockedEchoTime();
  TestOutputs();
  TestHarmony();
  printf("%d checks, %d failures\n", checks, failures);
  return failures ? 1 : 0;
}
