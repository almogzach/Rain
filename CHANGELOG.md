# Changelog

## v0.1 beta 20

- **Moving chords.** The SCALE knob (red screen, POSITION) has four new steps past the 12 scales, with the chords of Zach's "Crooked Sun": two triads at a time, in Lydian.
  - **13 Verse** and **14 Chorus**: four chords, two bars each.
  - **15 Song**: 64 bars of verses, choruses, a climax a tone up and a coda, then again.
  - **16 Machine**: one chord a bar from a loop of 7 triads against a loop of 11; the bass comes in an 8th after each chord.
- **The lanes take parts there.** Lane 1 is the bass. Of lanes 2 to 4, the fastest plays the chord's six notes from the top down, top note loudest; the slowest is a pad; the other one is a lead picked from the arpeggio's top three notes.
- A bar is 8 ticks: 8th notes at TRIG, or 16ths with the clock ratio at ÷2.
- **Their lights:** one green light among three red ones.
- The 12 scales and the factory presets sound exactly as in beta 19. Saved slots keep their scale, although the knob has more steps. Slots saved on beta 20 can play the wrong scale if you go back to an older beta.

## v0.1 beta 19

- **Hold MODE for 1.5 s to go straight to the master page** (fourth green page, the lane volumes), from any screen. It opens while MODE is still held. Turning a knob, or CV at POSITION or DENSITY, does not cancel the hold.
- **PITCH in octaves has moved** from holding MODE to holding **MODE + FREEZE** together for 1.5 s. Two green blinks: on; two red: off.
- MODE taps, MODE + LOAD (play / stop) and MODE at power-on (level meter) work as before. The sound, the presets and saved slots have not changed.

## v0.1 beta 18

- **The outputs can be split: dry on OUT L, effects on OUT R.** On the master page (fourth green page), hold LOAD and turn BLEND: the left half is stereo, as before, the right half is split. Each output is then mono. The four lanes and the audio input come out of OUT L; the echoes, chorus and reverb come out of OUT R.
- **Its lights:** with LOAD held on that page, lights 1 and 2 turn orange when split. In stereo they glow green, as before.
- While split, BLEND alone is the level of OUT R and leaves OUT L as it is. The master volume, DJ filter and tape work on both outputs, WIDTH does nothing, and each output has its own limiter, so loud effects do not pull the dry sound down.
- The switch goes where the knob points as soon as it is turned. LOAD + BLEND no longer changes the global dry/wet; BLEND alone still does.
- **Saved with each preset.** Factory presets and older saves are stereo and sound exactly as in beta 17. Going back to beta 17 is safe: it plays a split slot in stereo.

## v0.1 beta 17

- **The master page (fourth green page) is flipped.** POSITION, SIZE, DENSITY and TEXTURE alone are now the volumes of lanes 1, 2, 3 and 4. Hold LOAD and turn them for the master volume, width, DJ filter and tape. BLEND is the global dry/wet either way, as before.
- **Its lights follow:** the page shows the four lane volumes (green up to noon, orange above it, dim red when silent). With LOAD held, light 4 is on and the others glow.
- The sound, the presets and saved slots have not changed.

## v0.1 beta 16

- **Echoes stay echoes with a fast clock at TRIG.** The delay time follows the clock, and the clock ratio stored in each preset (up to x3) divided it further: with 16ths at 120 bpm the echoes of most presets came 31 to 125 ms after the note, with 24 PPQN 5 to 31 ms, where they melt into it. A clock tick shorter than 220 ms is now doubled until it is not, so the eight presets give at least 100 ms, still in time. Slower clocks are as before unless a ratio makes the tick that short, and so is the module without a clock.
- **A slightly uneven clock no longer moves the echo time**: it follows changes of more than 1.5%.
- With a fast clock, the shortest settings of the DELAY page's TIME are longer than before, in saved slots too. Nothing saved changed.

## v0.1 beta 15

- **Louder echoes.** The lanes go into the delay 6 dB hotter, so at the same knob settings the echoes come back twice as strong. With a lane's send and the delay's BLEND both full, an echo is about as loud as its note. Self-oscillation is no louder than before. How much the audio input sends is unchanged.
- **The reverb steps back while notes play.** Its return drops by up to 8 dB under the lanes and comes back in about a fifth of a second when they pause. The audio input does not push it down, but Rain's notes do push down the reverb of the audio input.
- Both apply to every preset and saved slot. No knob or saved setting changed.

## v0.1 beta 14

- **RELEASE (LOAD + TEXTURE) is about three times finer where notes turn from short stabs into full notes.** That change used to happen within about 13 degrees of the knob; now it takes about 42 (with a long GATE), from about 9 to 10:30. The range is still 30 ms to 12 s: 0.18 s is at about 8:40, 0.3 s at 11:30, 1.5 s just before 3 o'clock. The longest and shortest times are closer together than before.
- After each press of LOAD the knob carries on from the stored release, and squeezes the rest of the range into the travel that is left. For the finest control, hold LOAD, turn TEXTURE fully left first, then right.
- **Saved slots and factory presets keep their release times.** Slots saved on beta 14 play a different release if you go back to an older beta.

## v0.1 beta 13

- **Four new DX7 banks, 128 new sounds.** The sound knob (LOAD + BLEND) now has 13 steps, and TEXTURE picks one of 32 voices in each bank:
  - **10: pads and ambience**: slow pads, waves, rain, storm, birds.
  - **11: soft**: electric and pipe organs, flutes, voices, glass, soft keys and mallets.
  - **12: drums**: tabla, taiko, congas, bongos, toms, timpani.
  - **13: pipes, wood and metal**: pipes, bamboo, marimbas, wood blocks, gongs, bells, shakers.
- Sounds 10–12 used to repeat 5–7. Sounds 1–9 have not changed.
- Step 13 shows as all four lights red.
- **Saved slots keep their sounds**, although the knob has one more step. A slot that used the old 10, 11 or 12 now plays the new bank there. Slots saved on beta 13 can play the wrong sound if you go back to an older beta.
- The update takes about 2½ minutes to play, 12 seconds longer than beta 12.

## v0.1 beta 12

- **Clearer effects.** The reverb, delay and chorus no longer take in deep bass (below about 180 Hz in the reverb, 120 Hz in the delay and chorus), so it stops piling up in the tails. The lanes themselves keep all their bass. Every sound with effects changes a little, saved slots and the audio input included. A TONE already set further right than that works as before.
- **Fixed: the FM engine carried a rumble below hearing** (DC) with TIMBRE near fully left: up to 20% of its energy, thumping as notes started and stopped.
- **Glass Cathedral** (preset 1): less reverb, matched in loudness; its effects were louder than its notes.
- **Hyperion Arps** (preset 7): the pad on lane 2 plays an octave higher; it sounded an octave under its register.
- Slots you saved into keep their settings.

## v0.1 beta 11

- **A volume for each lane.** On the master page (the fourth green light), hold LOAD and turn POSITION, SIZE, DENSITY or TEXTURE for lane 1, 2, 3 or 4. Noon is the lane as it is, fully left is silent, fully right is +6 dB. The lane's echoes, chorus and reverb follow its volume.
- While LOAD is held there, the lights show the four volumes: green up to noon, orange above it, brighter = louder, dim red = silent.
- The volumes are saved with the preset. Factory presets and slots saved before start with every lane at noon and sound the same as on beta 10.
- LOAD + BLEND on that page is still the global dry / wet.

## v0.1 beta 10

- **Short, punchy notes per lane: turn a lane's RELEASE down** (LOAD + TEXTURE). Below 0.3 s (about 11 o'clock) the lane plays stabs, fully from about 10 o'clock down: its notes are cut short whatever GATE says, so the other lanes keep their long notes, and each note starts with a quick opening of the filter and a little extra level. Above that, RELEASE works as before.
- **The basses of Tresor 3AM, Dorian Drift and Kingston Dub play an octave higher.** Their DX7 sounds play below the note they are given, so much of the bass sat around 33 Hz: rumble rather than bass. Slots you saved into keep your sound.
- A saved sound with a RELEASE under 0.3 s will play shorter than on beta 9.

## v0.1 beta 9

- **Buttons ignore short contact gaps.** A button counts as let go only once its contact has stayed open for 30 ms. Before, a gap of 1 ms under a steady finger ended a LOAD hold, changed the lane, and made MODE + LOAD play and stop at once. Buttons act about 30 ms later when you let go.
- **LOAD lights up as you press it.** While LOAD is down, all four lights glow in the screen's color. The effect pages 1-3 show the sends, as before.
- **Fixed: the level meter for updates could close by itself.** Hold MODE at power-on: if you let go within 1.5 s the meter vanished and Rain started. It now stays until you press MODE again. The same fix for power-on + LOAD: letting go no longer counts as the first calibration step.

## v0.1 beta 8

- **Play and stop: press MODE and LOAD together.** Stopping fades everything to silence over about 2 seconds, the audio input included; the same press plays again, from the start of the loops.
- **No autoplay.** Rain powers on quiet and waits for a clock at TRIG or for MODE + LOAD.
- **It follows your sequencer:** a clock starts Rain from its first pulse, and when the clock stops Rain fades out, instead of going on at its own tempo. The internal tempo only starts with MODE + LOAD. A clock with long gaps (more than about two of its pulses) also stops and restarts it.
- Stopped with MODE + LOAD, Rain stays quiet even while a clock runs, until you press again.
- While stopped, the lights breathe slowly. Presets can be loaded and saved without a sound.
- The factory presets are Zach's Orchestra v3 set.

## v0.1 beta 7

- **TAPE saturates only when you push it.** Below a threshold the tape stage is now completely clean and at the same level at every setting; above it the sound bends softly into saturation. The threshold falls as you turn TAPE up: -6 dBFS just past zero, -12 dBFS at noon, -18 dBFS fully right, so the left half adds warmth (head loss, a little hiss) and only touches the loudest peaks, and the right half saturates more and more. Overcast's tape (used up to beta 6) had no clean zone and turned quiet sounds up by up to 6 dB.
- **The presets have their tape back** (Kyoto, Berlin, Desert, Reverse Dreams; Lo-fi Sunday at 0.3 instead of 0.6): warmth without saturation, 59-67 dB signal-to-distortion, all at -29.6 LUFS.
- A correction to beta 6: its distortion figures counted the old tape's level boost as distortion. Level-matched, beta 5's tape presets measured 37-53 dB; Lo-fi Sunday's TAPE 0.6 really did saturate (28 dB at its peaks). `test/preset_check.py` now matches levels before measuring.
- Update WAVs: in the input simulation, beta 7's WAV decodes from about -30 to +6 dBFS. Louder than that, the input clips (the level meter's red light) and an update may fail.

## v0.1 beta 6

- **Cleaner presets.** Kyoto, Berlin, Desert, Reverse Dreams and Lo-fi Sunday had the master TAPE up, and the tape stage saturates by design: 12-34 dB signal-to-distortion (Lo-fi Sunday worst). TAPE is now off in every preset; every preset measures 59-68 dB (`test/preset_check.py`). Berlin's bass is now DX7 BASS 1 and Lo-fi Sunday's BILL BASS (the old ones needed a harsh brightness to be heard); levels re-matched (-29.6 LUFS).
- **Cleaner held engines** (strings, organ, choir, FM): 6 dB of their level moved after the lane filter, so its input saturator works a quarter as hard. Same sound and level.
- **Level meter for updates:** hold MODE at power-on, play the update WAV: the lights show the level at IN exactly as the update screen does (green, green, orange, red). Set it to green-green-orange, power off, then flash. The update screen itself (the stock bootloader) only shows its meter once data arrives, so it can't help you set the level. LOAD in this mode: the CPU meter.
- `test/flash_sweep.py`: an update WAV through a model of the input into the real decoder, across levels and lossy copies.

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
