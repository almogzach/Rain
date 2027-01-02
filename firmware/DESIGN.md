# Rain for Clouds — design and panel reference

Replacement firmware for the original Mutable Instruments Clouds (18HP). A Marbles-style random generator plays four lanes of Overcast's sounds: Strings, Organ, Choir, FM, and the DX7 engine with its five banks. Each lane can be sent to Overcast's delay, chorus and plate reverb, and everything goes through the master section. Clouds has no CV or gate outputs, so Rain plays its own sounds: random pulses and notes in a scale, clocked from TRIG or by an internal tempo.

It is a sibling of [Overcast](https://github.com/almogzach/overcast) and reuses its engines, effects, flash layout and tools unchanged (the `overcast` submodule, linked as `poly4` in the build tree).

## Flashing

Same as Overcast: hold FREEZE while powering on, then play `Rain v0.1-beta13 firmware.wav` into IN L. Set the level first with the level meter (power-on + MODE, below): green, green, orange, never red. In the input simulation (`test/flash_sweep.py`) the WAV decodes from about -30 to +6 dBFS; above 0 dBFS the input clips and an update may fail.

- Calibration (sector 1) is shared with stock Clouds and Overcast.
- Overcast's saved sounds are not loaded. Rain starts with its eight factory presets, and its first save (FREEZE + LOAD) erases Overcast's save sector.
- To go back, flash Overcast's WAV.
- At power-up the lights fill **red**, then flash green. Overcast's fill is green, so you can tell which firmware is running.

## How it plays

- **Clock:** patch a clock into **TRIG**. Each pulse is a tick. With no clock, MODE + LOAD starts the internal tempo (8th notes).
- **Play and stop (beta 8):** Rain powers on quiet. **MODE + LOAD** pressed together (it acts at the second press) starts it, and stops it again.
  - Stop: no new notes; everything at the output, the audio input included, fades to silence over 2 s, then the lanes and effects are emptied.
  - Play: every lane starts its loop from the first step, at once, or on the next pulse if a clock is running.
  - A clock at TRIG starts Rain from its first pulse. When it stops for about two ticks (4 s at most), Rain stops too, and waits for it. The internal tempo never takes over by itself.
  - Stopped with MODE + LOAD, Rain stays quiet even under a running clock, until MODE + LOAD again.
  - Presets can be browsed, loaded and saved while stopped; it stays quiet. Whether it plays is not saved.
  - While stopped, the screen's lights breathe slowly.
- **Lanes:** each lane has its own **rate** (steps per tick, from ÷16 to ×6). On each step the lane plays a note with a chance set by its **density**. The note is drawn at random around the lane's **register**, as far as its **range** allows, and snapped to the **scale**.
- **Root:** PITCH (±2 octaves, in semitones) plus V/OCT, so a sequencer can change the key.
- **Lock (Marbles' DEJA VU):** each lane keeps its last random draws in a loop of LENGTH steps.
  - LOCK fully left: always fresh.
  - Towards noon: more of the loop comes back.
  - Noon: locked.
  - Past noon: the locked notes in shuffled order.
  - FREEZE holds the loop whatever LOCK says.
- **Voices:** one voice per lane. A new note takes over from the previous one: legato on the held engines, a 4 ms fade on the DX7. The delay and reverb carry the tails.

## Panel

**Orange screens: lanes 1–4** (LOAD tap = next lane)

| Knob | Turn | LOAD held + turn |
|---|---|---|
| POSITION | Density: chance per step (fully left = lane off) | Rate: ÷16 ÷8 ÷6 ÷4 ÷3 ÷2 **×1** ×3/2 ×2 ×3 ×4 ×6 |
| SIZE | Range: from one note up to ±2 octaves of the scale | Register: −2 … +2 octaves (noon = C4 with PITCH at noon) |
| DENSITY | Filter cutoff (Juno, 250 Hz – 14.4 kHz) | Attack, 1 ms – 8 s |
| TEXTURE | Timbre (DX7: voice 1–32 of the bank) | Release, 30 ms – 12 s, `kReleaseCurve` (below 0.3 s: stabs, beta 10) |
| BLEND | Character (DX7: brightness) | Sound (13 steps) |

The 13 sounds, in knob order:

1. Strings
2. Organ
3. Choir
4. FM
5. DX7 bass and synth
6. DX7 keys, mallets, bells
7. DX7 organ, pads, strings
8. DX7 orchestra
9. DX7 electric pianos
10. DX7 pads and ambience (beta 13)
11. DX7 soft organs, winds, voices, keys (beta 13)
12. DX7 drums (beta 13)
13. DX7 pipes, wood, metal (beta 13)

Sounds 10–13 are Rain's own banks (`dsp/rain_banks.*`, voices in `dsp/banks/README.md`). Up to beta 12, sounds 10–12 were user-bank slots that repeated 5–7; Rain no longer reads Overcast's user banks.

**Red screen: the generator** (MODE tap from the lanes)

| Knob | Turn | LOAD held + turn |
|---|---|---|
| POSITION | Scale (12), moving harmonies (4) | Tempo: internal 30–180 BPM, or the external clock's ratio ÷4 … ×4 (noon ×1) |
| SIZE | Lock: random … locked (noon) … shuffled | Dynamics: random loudness per note |
| DENSITY | Steps: thins the scale to its strongest notes, down to the root | Gate: note length (part of the lane's step) |
| TEXTURE | Loop length: 1 2 3 4 5 6 7 8 10 12 14 16 | Scatter: random stereo position per note |
| BLEND | Jitter: notes up to 45% of a step late | Filter envelope: each note opens its lane's filter |

The scales, in knob order (notes shown from C; the step light is green for 1–4, orange for 5–8, red for 9–12):

| # | Scale | Notes from C | Strongest → weakest (what STEPS keeps) |
|---|---|---|---|
| 1 | Major | C D E F G A B | C G E D A B F |
| 2 | Dorian | C D E♭ F G A B♭ | C G E♭ B♭ D A F |
| 3 | Phrygian | C D♭ E♭ F G A♭ B♭ | C G E♭ D♭ B♭ A♭ F |
| 4 | Lydian | C D E F♯ G A B | C G E F♯ B D A |
| 5 | Mixolydian | C D E F G A B♭ | C G E B♭ D A F |
| 6 | Minor | C D E♭ F G A♭ B♭ | C G E♭ B♭ F A♭ D |
| 7 | Harmonic minor | C D E♭ F G A♭ B | C G E♭ B A♭ D F |
| 8 | Major pentatonic | C D E G A | C G E D A |
| 9 | Minor pentatonic | C E♭ F G B♭ | C G E♭ B♭ F |
| 10 | Hijaz | C D♭ E F G A♭ B♭ | C G E D♭ A♭ B♭ F |
| 11 | In-sen | C D♭ F G B♭ | C G F D♭ B♭ |
| 12 | Whole tone | C D E F♯ G♯ A♯ | C E G♯ D F♯ A♯ |

**Moving harmonies (beta 20, `harmony.h`):** SCALE has 16 steps; 13-16 are progressions of polychords (triad A, then triad B in close position above its fifth) in Lydian, taken from Zach's "Crooked Sun": 13 Verse, 14 Chorus (2 bars a chord), 15 Song (V V C V climax V C coda, 64 bars, the climax +2 semitones), 16 Machine (1 bar a chord, 7 triads x 11 triads; those two sequences are our own). A bar is 8 ticks after the clock ratio. Step lights: one green among red.

- `LanePart()`: lane 1 bass; lanes 2-4 by rate: fastest arp, middle lead, slowest pad (ties: lower lane faster).
- Arp: top down from each chord's start, top note always and at full velocity, the others x0.4 and at twice the density's chance. Lead: one of the top three an octave down, no tritone or semitone over the bass root; off the beat, a scale step towards the next pick with a chance of RANGE. Bass: root on each chord change. Gates end with the chord.
- Machine delays lane 1 by one tick. STEPS >= 0.5: triad A alone.
- Saves: global byte 47 = number of SCALE steps (0 = 12), converted on load like the sounds.

STEPS keeps the whole scale over the first fifth of its travel, then drops notes from the right of the last column, down to the root alone over the last tenth.

**Green screens: effects 1–4** (MODE tap, as Overcast). The delay, chorus and reverb are send effects (beta 3; the delay since beta 2): on each of those pages, hold LOAD and turn POSITION, SIZE, DENSITY or TEXTURE to set how much of lane 1, 2, 3 or 4 goes into that effect (BLEND does the same for the audio input). While LOAD is held, the lights show that page's sends: green (brighter = more), dim red for lanes kept out. Each page's BLEND sets how loud that effect comes back; a lane's dry sound always stays as it is, so a lane with no sends is completely dry. The master page has no sends: it works on everything. There, POSITION, SIZE, DENSITY and TEXTURE are the volumes of lanes 1, 2, 3 and 4 (beta 11; without LOAD since beta 17): noon as it is, left to silent, right to +6 dB; the lights show the volumes (green up to noon, orange above, dim red = silent). LOAD + the same knobs: master volume, width, DJ filter, tape; light 4 stays on and the others glow.

- **Echoes take the effects of the lanes that made them:** the delay's echoes go on into the chorus and reverb as much as the lanes feeding the delay send there (an average of their sends, weighted by how loud each lane has been in the delay over the last half second). The chorus goes on into the reverb the same way.
- **Factory:** piano, vibraphone and the input in the delay; every lane and the input in the chorus and the reverb. Beta 1–2 saves load with every lane in chorus and reverb, their old dry/wet turned into the return level with the same balance.

| Knob | 1 Delay | 2 Chorus | 3 Reverb | 4 Master |
|---|---|---|---|---|
| POSITION | Time: ¼ ⅓ ½ ⅔ ¾ 1 1⅓ 1½ 2 3 4 6 ticks | Rate | Pre-delay | Lane 1 volume |
| SIZE | Feedback | Depth | Decay | Lane 2 volume |
| DENSITY | Tone | Tone | Tone | Lane 3 volume |
| TEXTURE | Wow / flutter | Mode | Modulation | Lane 4 volume |
| BLEND | Echo level | Chorus level | Reverb level | Global dry/wet |
| LOAD + POSITION … TEXTURE | Lane 1–4 send | Lane 1–4 send | Lane 1–4 send | Master volume, width, DJ filter, tape |
| LOAD + BLEND | Input send | Input send | Input send | Outputs: left half stereo, right half split (beta 18) |

**Buttons:**

- MODE: tap to go lanes → generator → FX 1 → 2 → 3 → 4 → generator. Hold 1.5 s (beta 19): straight to the master page (FX 4), from any screen; it opens while MODE is still down, and a moving knob or CV does not cancel it.
- MODE + FREEZE held together 1.5 s: PITCH in octaves on/off (until beta 18, MODE alone). Counted from the second press; neither button does anything else then.
- MODE + LOAD: play / stop (two green blinks: playing; two red: stopped).
- LOAD: tap to go back to the lanes, or to the next lane (when it is let go). While it is down all four lights glow in the screen's color; on effect pages 1-3 they show the sends (beta 9); page 4 shows the lane volumes while LOAD is up (beta 17).
- FREEZE: tap to hold the loop (FREEZE light on). Hold 1 s and let go to turn the reverse delay on or off.
- FREEZE held + POSITION: browse the 8 presets (beta 4, below). Let go of FREEZE to load the one shown.
- FREEZE + LOAD: save into the preset (the one browsed to, or the current one), when either button is let go. Hold both 3 s (the lights fill red from 1 s): that slot goes back to its factory preset and plays.
- Power-on + LOAD: V/OCT calibration, as on Overcast.
- Power-on + MODE: level meter for updates. The lights show the audio at IN with the stock bootloader's own meter (clouds::Meter, its lut_db scale and PaintBar: light 1 fills from -24 to -18 dB, light 2 to -12, light 3 orange to -6, light 4 red to 0). Aim for green, green, orange. The bootloader shows its meter only once a packet has decoded, so it can't be used to set the level. LOAD: CPU meter; MODE: play. The meter stays on after MODE is let go, however soon (beta 9; before, letting go within 1.5 s closed it).

**Jacks:**

- TRIG: clock in.
- V/OCT: transposes the scale.
- FREEZE jack: holds the delay and reverb.
- SIZE CV: lock (DEJA VU CV).
- TEXTURE CV: density of every lane.
- BLEND CV: range of every lane.
- POSITION and DENSITY CV: added in hardware to their knobs.
- IN L/R: through the effects, as on Overcast.

**Lights:**

- Lane screens: the lane's light is orange, and each lane's light flashes green when it plays.
- Generator screen: the lights glow dim red and flash red on notes.
- Stepped knobs (scale, length, rate, register, sound, delay note, chorus mode, tempo ratio) show their step for a moment: the light gives the step 1–4 of its group, green for steps 1–4, orange for 5–8, red for 9–12; step 13 (sound) lights all four red.

## Presets (beta 4)

Eight slots. A slot plays its factory preset until you save into it.

- **Browse:** hold FREEZE; after a quarter second the light shows the current preset (green 1–4, orange 5–8, the light 1–4 of its group). Turn POSITION: the light follows (relative, from the current preset; the knob's ends reach presets 1 and 8). POSITION's own parameter does not move, and takes the knob over relatively afterwards.
- **Load:** let go of FREEZE. The sound fades out (80 ms), the slot's sound loads, the lanes and the delay, chorus and reverb start empty, the generator draws the preset's loops from its own seed (a preset opens with the same phrase every time), and it plays. The panel stays where it was (screen, lane, page); the loop hold is released. Back on the preset it started from: nothing happens (a cancel). A load does not write flash.
- **Save:** FREEZE + LOAD, in either order, let go of either: the whole sound goes into the browsed slot (or the current one) and that slot becomes the power-on preset. Four orange blinks.
- **Factory restore:** hold FREEZE + LOAD 3 s. The target slot's light shows for 1 s, then the four lights fill red; at 3 s the slot is a factory slot again, and loads.
- **Power-on:** the last slot saved into (preset 1 at first). A user slot comes back as it was saved, panel position included.
- **Flash:** the eight slots are one 840-byte block (`Bank`, magic 0xd6) in sector 11, written with stmlib's ParsimoniousSave (about 150 saves between sector erases). Beta 1–3 saves are not read: the slots start as the factory presets.

| # | Preset | Scale | Tempo | Loop | Lanes (1–4) | Effects |
|---|---|---|---|---|---|---|
| 1 | Rain | Dorian, 6 notes | 73 | 8 steps, comes and goes | DX7 VIC RHODES C3 ×1 · VIBE 1 C4 ×2 · Strings C2 ÷4 · Choir C3 ÷8 | Dotted delay on piano and vibes; little chorus; 7.6 s plate on all |
| 2 | Kyoto | In-sen | 66 | 7 steps, mostly repeats | DX7 KOTO C4 ×1 · FM flute C5 ÷2 · Strings drone C2 ÷8 · DX7 BELL C C4 ÷6 | 1-tick tape echo (wow) on koto, flute, bell; chorus on the flute only; 6 s plate |
| 3 | Glass Cathedral | Lydian, 6 notes | 50 | 8 steps, mostly new | DX7 ICE PAD 2 C4 ÷4 · FM glass C5 ×1 · Strings C2 ÷8 · Choir C4 ÷6 | 1⅓-tick delay, 10 repeats, on the glass only; ensemble chorus on pad, strings, choir; 18 s plate |
| 4 | Berlin | Minor, 5 notes | 118 | 6 steps, locked | DX7 BASS 1 C2 ×2 · DX7 ANALOG A C4 ×4 · Saw strings C3 ÷4 · FM bells C5 ×1 | ¾-tick delay on arp and bells; chorus II on the pad; short plate, bass dry |
| 5 | Desert | Hijaz | 84 | 12 steps, evolving | DX7 SITAR C4 ×2 · Choir "ah" C3 ÷4 · DX7 CELLO 1 C2 ÷2 · FM reed C4 ×1 | ⅔-tick warbling tape echo on sitar and reed; no chorus; dark 5 s plate |
| 6 | Reverse Dreams | Whole tone | 60 | 12 steps, shuffled | DX7 SOFT EP C4 ×1 · DX7 Etherial5a C3 ÷4 · DX7 GLOKENSPL C5 ×3/2 · Strings C2 ÷8 | Reverse delay 1½ ticks on EP, pad, glock; chorus I+II; airy 10 s plate; wide |
| 7 | Chamber | Harmonic minor, 5 notes | 92 | 16 steps, mostly repeats | DX7 CELLO 1 C2 ÷2 · VIOLAS C3 ×1 · VIOLINS 2 C4 ×1 · FR HORNS C3 ÷4 | No delay, no chorus; a 3 s hall plate; legato |
| 8 | Lo-fi Sunday | Mixolydian, 5 notes | 82 | 8 steps, mostly repeats | DX7 WINTRHODES C4 ×1 · Organ, rotary slow C3 ÷4 · DX7 BILL BASS C2 ×1 · Choir "oo" C3 ÷8 | Wobbly dotted echo; chorus on piano and choir; small room; DJ low-pass; jitter 0.55 |

TAPE (beta 7) is linear and at unity gain below a threshold that falls from -6 dBFS (just past 0) to -12 at noon and -18 fully right, and saturates softly above it; the presets use it for warmth below its threshold (Kyoto 0.15, Berlin 0.25, Desert 0.35, Reverse Dreams 0.05, Lo-fi 0.3). Every preset measures 59–67 dB signal-to-distortion with `test/preset_check.py` (level-matched), 64–74 dB on the dry path. All in C at PITCH noon. Their volumes are set so that each measures −29.6 LUFS like preset 1 (`test/render.cc --presets`, gated K-weighted loudness); lanes within a preset are balanced to a few dB of each other. Seeds were chosen with `test/seed_search.cc` so every lane plays about as often as its density asks (a locked loop with an unlucky seed can leave a lane silent), and from their opening notes for the locked bass lines (Berlin: C B♭ E♭ G C; Lo-fi: C B♭ D C). CPU: 71–79% with every lane busy (beta 7) (`cpu_estimate.py --presets`).

## Factory sound (preset 1)

C dorian at PITCH noon, 73 BPM internal tempo, LOCK at 10 o'clock (loops come and go).

| Lane | Sound | Register | Rate | Notes |
|---|---|---|---|---|
| 1 | DX7 electric piano (VIC RHODES) | C3 | ×1 | density 0.42 |
| 2 | DX7 vibraphone (VIBE 1) | C4 | ×2 | sparse |
| 3 | Strings, slow attack | C2 | ÷4 | a slow bass line |
| 4 | Choir, 1.5 s attack | C3 | ÷8 | very sparse |

Effects: a dotted delay (1.5 ticks) on the keys, a long plate on everything (return 0.56), and a little chorus.

## Under the hood

- `generator.*`: clock, lanes, scales (`scales.h`), lock loop (seeded per preset). `state.*`: panel state, saved record (magic 0xd5; Overcast's is 0xb7), the preset bank (magic 0xd6). `presets.*`: the eight factory presets. `settings.*`: the slots (`PresetSlots`, also in the host tests) and flash.
- **Gain staging (beta 6):** the held engines enter the lane filter 6 dB lower and get it back after the filter (`kHeldTrimDb`, `kHeldPostFilterGain`); the DX7 lanes keep Overcast's -4.4 dB before, +18 dB after. The filter's input saturator stays below 1% on every engine.
- **Master (beta 7):** `dsp/rain_master.h` is Overcast's master with a new tape stage: `KneeClip(x · drive, 0.5) / drive`, drive 2^(2·TAPE) (0 to +12 dB). Unity gain and exactly linear below 0.5 / drive (-6 dBFS just past 0, -12 at noon, -18 fully right), soft saturation above it up to a ceiling 6 dB higher; then Overcast's head loss (16 kHz → 6 kHz) and hiss (up to -66 dBFS). `TestTape` checks the level, the clean zone and the saturation. Overcast's tape (a cubic clipper with makeup gain) distorted at every level and turned quiet signals up by up to 6 dB.
- **Rain's DX7 banks (beta 13):** `tools/gen_rain_banks.py` writes `dsp/rain_banks.cc` from `dsp/banks/*.syx`; `dsp/rain_voice_trim.inc` holds each voice's level, measured through a lane. `LaneBank()` / `LaneBankTrim()` number the lane's banks: 0–4 Overcast's, 5–8 Rain's. The submodule is untouched. The engine ignores a patch's transpose, so voices that sounded an octave low have doubled operator ratios instead. `TestRainBanks`.
- **Number of sounds in a save (beta 13):** the sound is saved as a knob position, so byte 11 of each lane's record stores how many sounds the knob had (0 = 12, up to beta 12), and `UnpackRecord` moves the position to the same sound. Add new sounds at the end. The record version stays 3. `TestSoundSaves`.
- **Echo time with a clock (beta 16):** `Controls::SetDelayTime` follows the clock's tick (period / tempo ratio) only when it moves by more than `kEchoTickTolerance` (1.5%), and doubles it until it is at least `kMinEchoTick` (220 ms); then the TIME knob's 1/4..6 ticks, halved while past 1 s, as ever. When the clock stops, the time stays. The internal tempo is untouched. `TestClockedEchoTime` runs real TRIG edges through the controls and the generator. Long, dense notes still cover their own echoes, whatever the time.
- **Echo level (beta 15):** the lanes' delay sends are multiplied by `kLaneDelayDrive` (2, +6 dB) in `Processor::Process`; the audio input's is not. Driving the input, not the return, leaves the self-oscillation level (set by the delay's own limiter) alone. Echo against the dry lanes: -12.3 to -6.3 dB on average in the presets, -2.8 to +3.2 dB with every send and BLEND full. The echo routing weights count it.
- **Reverb duck (beta 15):** an rms follower on the dry lanes (not the input; about 5 ms up, 200 ms down) takes the reverb return down by up to 8 dB (`kReverbDuck`), fully from an rms of 0.05; one quiet lane alone ducks it part of the way. Once per block, ramped with the return. `TestEchoLevelAndDuck` checks both.
- **Low cut (beta 12):** `dsp/rain_plate_reverb.cc`, `rain_tape_delay.cc` and `rain_chorus.h` are generated from Overcast's effects by `tools/fork_effects.py`: the low cut each one already runs never goes below 180 Hz (reverb, 2 poles) or 120 Hz (delay and chorus, 1 pole); Overcast leaves it at 20 Hz up to noon on TONE. Same filters, no added CPU. Effects below 150 Hz: 6-17 dB lower in the eight presets. `TestLowCut`.
- **FM DC (beta 12):** the 1:1 stack carries DC; a 10 Hz blocker per voice, ahead of the note's gain so that it leaves no tail (`fork_engines.py`). Overcast's FM still has it. `TestFmDc`.
- **Lane volumes (beta 11):** `G_LANE_VOLUME_1..4`, gain 2 × knob (exactly 1 within ±0.02 of noon), multiplied into the lane's post-filter level in `Lane::Render`: after the filter's saturator, ahead of the sends. They weigh in the echo and chorus routing, and a silent lane is the first the CPU governor drops. Saved in byte 10 of each lane's record, which older saves left at 0: 0 = noon, 1–255 = 0–1. The record version stays 3 and the bank 840 bytes. `TestLaneVolumes`.
- **RELEASE curve (beta 14):** knob to seconds is exponential between the points of `kReleaseCurve` (`dsp/lane.h`): 0.18–0.3 s, where the stab cap grows from 71 ms to the whole gate, takes 28% of the travel (8.5% on beta 13's single exponential). `Record::release_curve` (a spare byte, 0 up to beta 13) says which curve a save used; `UnpackRecord` converts 0 to the same time. Raise it if the curve changes. The relative takeover after each LOAD press still squeezes the range into the travel left. `TestReleaseCurve`.
- **Stabs (beta 10):** in `Lane::Render`, a RELEASE under 0.3 s (fully from 0.18 s down) caps the note's hold at 35 ms + 0.2 × release, whatever GATE says (the cap grows without limit towards 0.3 s), and a 28 ms decay from each strike opens the lane filter by up to 2 octaves and lifts the level by up to 3.5 dB. It is per lane, where GATE and FILTER ENV are shared. `TestStabs`. Many DX7 basses sound an octave under their note: register C2 is 33 Hz.
- **Buttons (beta 9):** `Ui::Tick` bridges contact gaps: a button is let go after 37 ms of open debounced readings (`kReleaseTime`), so gaps under 30 ms are ignored. `clouds::Switches::pressed()` alone drops at the first open reading. `TestContactGaps` runs the panel through the same debouncer.
- **Play / stop (beta 8):** the state lives in `Generator` (`Start`, `Stop`), so notes start on the exact block of a clock pulse. `Ui` detects MODE + LOAD, the SysTick hands it to `Generator::RequestPlayToggle()`, and the audio block passes `playing()` on to `Processor::set_playing()`, which has its own gain: a preset change or a save uses the mute and must not un-silence a stopped module. `Generator::Init` and `Processor::Init` leave both playing (render and test tools); `rain.cc` calls `WaitForClock()` and `StartStopped()`. `TestPlayStop` runs the whole path as `rain.cc` wires it.
- `dsp/lane_engines.h` is generated from Overcast's `poly4/dsp/engines.h` by `tools/fork_engines.py`. It is the same DSP, with one voice per lane, the ensemble/rotary moved after the lane filter, and the Choir's formants on one channel. `dsp/lane_dx.h` is Overcast's DX7 engine for a lane. `dsp/mono_juno_filter.h` is Overcast's Juno filter on one channel.
- **Split outputs (beta 18):** `G_OUTPUTS` (always 0 or 1, in the record's spare byte 7, 0 in older saves) puts the dry bus (lanes and input, 0.5 × (L + R)) on OUT L and the returns × global mix (0.8 × (L + R), which keeps the presets' stereo balance of effects to dry within 2 dB) on OUT R, in step 5 of `Processor::Process`. Switching crossfades over 20 ms. In the master the width stage is bypassed and the limiter has a gain per side; in stereo one gain serves both and the output is bit-identical to beta 17's. The knob is a switch without relative takeover (`OutputsValue`, ±0.04 around noon changes nothing). Lights with LOAD held: 1 and 2 orange = split.
- `dsp/rain_processor.*`: lanes + input → four buses in one pass (dry, delay, chorus, reverb sends) → tape delay (fully wet, 1.0 s here) → chorus (fully wet; echoes join its bus) → plate (wet; echoes and chorus join) → dry + returns × global dry/wet, × 0.768 (keeps beta 2's level) → master. Functions are aligned to 16 bytes (`-falign-functions=16`): without it, where the linker put the DX7 and delay loops moved the estimate by up to 8%.
- **CPU governor:** past 85% load, the quietest lane fades out (4 ms).
- **CPU estimate** (`test/cpu_estimate.py`, the same emulator model as Overcast; beta 7: presets 71–79%, worst 88.6%):
  - factory sound: 72% (beta 2: 70%);
  - four DX7 lanes: 75–77%;
  - worst case (four organ lanes with every effect heavy): 88% (beta 2: 85%); past 85% the governor fades out the quietest lane.

Build: `./build.sh` at the repository root. Tests, from `eurorack/` (after a build, which links `rain` and `poly4` there):

- `bash rain/test/build_host.sh rain_test` (1110 checks);
- `bash rain/test/build_probes.sh && python3 rain/test/preset_check.py` (preset loudness and distortion), `python3 rain/test/flash_sweep.py build/rain/rain.wav build/rain/rain_final.bin` (update WAV robustness);
- `python3 rain/test/main_loop_check.py build/rain/rain.elf` after every build: the main loop must re-read the panel's requests (`ui.h`'s `request_` is volatile; without it, betas 1–4 never saved or loaded);
- `bash rain/test/build_host.sh render`, then `build/rain_test/render out.wav --demo` (audition), `--preset N` (one preset) or `--presets` (all eight, `seconds` each);
- `bash rain/test/build_host.sh seed_search`, then `build/rain_test/seed_search N` (a preset's loop seed);
- `bash rain/test/build_bench.sh && python3 rain/test/cpu_estimate.py $PWD/build/rain_bench/bench.elf [--presets|--all]`.
