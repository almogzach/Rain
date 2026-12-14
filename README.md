# Rain for Clouds

Alternative firmware for the Mutable Instruments **Clouds** module. A Marbles-style random generator plays four lanes of sounds in a scale, through delay, chorus and plate reverb.

<p align="center"><img src="docs/img/cover.png" width="420" alt="Rain for Clouds manual cover: a sketch of the module, with red lights, in the rain"></p>

- **Download page:** [almogzach.github.io/Rain](https://almogzach.github.io/Rain/): the firmware WAV (v0.1 beta 2, about 2 minutes), the manual (PDF) and a one-minute demo.
- **Sister firmware:** [Overcast for Clouds](https://github.com/almogzach/overcast), a four-voice chord synth. Rain shares its sounds and effects.

## What it does

- **Four lanes:** each lane is one voice with its own sound, rate (÷16 to ×6 per clock tick), density, range, register, Juno-style filter and envelope.
- **12 sounds:** Strings, Organ, Choir, FM, and the 6-operator DX7 engine with five banks (bass and synth; keys, mallets and bells; organ, pads and strings; orchestra; electric pianos), plus three user-bank slots.
- **The generator:** 12 scales (major, the modes, harmonic minor, pentatonics, Hijaz, In-sen, whole tone). STEPS thins a scale to its strongest notes, down to the root. LOCK works like Marbles' DÉJÀ VU: each lane keeps its last draws in a loop of 1 to 16 steps and plays them again, holds them, or shuffles them. Jitter, gate, dynamics and stereo scatter shape each note.
- **Clock and key:** a clock into TRIG drives everything, with ratios from ÷4 to ×4; with no clock, an internal tempo of 30–180 BPM. PITCH and V/OCT set the key.
- **Effects:** a tape delay in time with the clock, with a send for each lane and the input; chorus (4 modes); plate reverb; master (volume, width, DJ filter, tape, dry/wet). The audio input runs through the effects too.
- **Factory sound on power-up:** a DX7 electric piano, a vibraphone, a slow string line and a choir, in C dorian at 73 BPM. It plays as soon as you patch the outputs.

## Flashing

Rain installs with Clouds' own audio bootloader, so you need no programmer.

1. Unpatch everything. Connect a phone or computer output to **IN L**. Use a cable, mute notifications and turn off any EQ.
2. Hold **FREEZE** while powering on. The FREEZE light blinks slowly while it waits.
3. Play the firmware WAV from the [download page](https://almogzach.github.io/Rain/) (about 2 minutes) at about 75% volume. Aim for 2–3 lights, orange at most, and trim with IN GAIN.
4. Let it play to the end. The module restarts by itself: a **red** fill, then green flashes, means Rain is in. Four red blinks mean the signal was too weak or noisy: press FREEZE, adjust the level and play it again.

Flashing never touches the bootloader or your V/OCT calibration, which Rain shares with Clouds and Overcast. Rain starts from its own factory sound; its first save (FREEZE + LOAD) replaces Overcast's saved sounds. To go back, play Overcast's or the official Clouds update file the same way.

## Dual boot with Overcast

One WAV, `Overcast v1.1 + Rain v0.2 dual boot.wav` (about 4 min 46 s), installs both firmwares together. Flash it the same way.

- **Switching:** hold **MODE + LOAD** together for 3 seconds. The lights fill in the other firmware's colour (green for Overcast, red for Rain), and it restarts into it.
- **At power-on:** the module starts the firmware you used last. Hold MODE + LOAD while powering on to start the other one.
- **Saved sounds:** each firmware keeps its own.

## Building from source

You need `arm-none-eabi-gcc` (tested with Arm GNU Toolchain 13.2.rel1), `make`, and Python 3 with numpy.

```sh
git clone https://github.com/almogzach/Rain.git
cd Rain
./build.sh
```

`build.sh` fetches the two submodules it needs and builds the flash images and WAVs into `build/`: Rain alone, and Overcast + Rain dual boot.

- **Source:** `firmware/`. It builds inside Mutable Instruments' [eurorack](https://github.com/pichenettes/eurorack) tree (a submodule) as `rain`, next to [Overcast](https://github.com/almogzach/overcast) (a submodule, linked as `poly4`), whose engines, effects, flash layout and tools it uses unchanged.
- **Design and panel reference:** [firmware/DESIGN.md](firmware/DESIGN.md).
- **Changes:** [CHANGELOG.md](CHANGELOG.md).
- **Tests** (from `eurorack/`, after a build): `bash rain/test/build_host.sh rain_test && build/rain_test/rain_test`. The CPU estimate is in `firmware/test/cpu_estimate.py`.

## Hardware

Written for the original Mutable Instruments Clouds (18HP, STM32F405). Clones built on the same hardware should work, but they are untested.

## Credits and licence

Rain is built on Émilie Gillet's open-source Mutable Instruments code (Clouds drivers, stmlib, the audio bootloader, and Plaits' DX7 engine and banks), through Overcast. Rain's own code is released under the [MIT License](LICENSE).

Rain is unofficial firmware. It is not made or endorsed by Mutable Instruments. "Mutable Instruments" and "Clouds" are used only to say which module it runs on.
