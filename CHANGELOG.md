# Changelog

## v0.1 beta 5

- **Fixed: saving and loading presets did nothing on the module** (betas 1–4). The main loop read the panel's requests once and never again, so FREEZE + LOAD, preset loads and the V/OCT calibration save were ignored. `test/main_loop_check.py` now checks every build for this.
- **Fixed: a 1 ms blip after power-on and after a preset change:** the delay and chorus started dry for their first block, so the audio input (if sent to them) passed through their returns, on into the reverb.
- New test: every source (lanes 1–4, input) into every effect alone, nothing leaking into effects it is not sent to, LOAD + knob on each page moving its own send, sends kept by saves and presets.

## v0.1 beta 4

- **Eight presets.** Hold FREEZE and turn POSITION to browse them (the light: green 1–4, orange 5–8); let go of FREEZE to load. Turning back to where you started cancels.
- **Saving goes into a preset:** FREEZE + LOAD saves into the browsed preset (or the current one). Holding both 3 s brings that slot back to its factory preset (the lights fill red).
- **Eight factory presets,** each with its own scale, tempo, loop, sounds and routing: Rain (the beta 1–3 factory sound), Kyoto, Glass Cathedral, Berlin, Desert, Reverse Dreams, Chamber, Lo-fi Sunday. All at the same loudness.
- A preset change fades out, starts the lanes and effects clean and opens with the preset's own phrase.
- FREEZE held 1 s now switches the reverse delay when you let go.
- Beta 1–3 saves are not carried over: the slots start as the factory presets.

## v0.1 beta 3

- **Chorus and reverb sends per lane,** like the delay's: on the chorus and reverb pages, hold LOAD and turn POSITION, SIZE, DENSITY or TEXTURE for lanes 1–4, BLEND for the audio input. The lights show the sends while LOAD is held.
- **Each effect page's BLEND is now its return level.** A lane's dry sound always stays; a lane with no sends is completely dry.
- **Echoes take the effects of the lanes that made them** (a lane in delay but not in reverb gets dry echoes).
- The factory sound is unchanged. Beta 1–2 saves load with every lane in chorus and reverb and the same effect balance.

## v0.1 beta 2

- **Delay sends per lane:** the delay works on the lanes you send to it. On delay page 1, hold LOAD and turn POSITION, SIZE, DENSITY or TEXTURE for lanes 1–4, BLEND for the audio input. While LOAD is held the lights show the sends. Chorus, reverb and master still work on everything.
- **Delay BLEND** now sets how loud the echoes come back; the sent lanes' dry sound stays as it is.
- **Factory:** the piano, the vibraphone and the input go into the delay; the strings and the choir stay out of it.
- Beta 1 saves load, with the factory sends.

## v0.1 beta 1

- First build: four lanes with Overcast's sounds, a Marbles-style generator (12 scales, steps, lock loop, jitter, gate, dynamics, scatter), clock on TRIG or an internal tempo, and Overcast's delay, chorus, plate reverb and master.
