# junop1

A Juno synth engine for the OP-1 Field, fitted to measurements of a real Roland JU-06A: both of its sides, the JUNO-106 and the JUNO-60. One DCO (saw, pulse, sub, noise), the 106's high-pass section, a 24 dB low-pass, the Juno's own envelope and LFO, and the JU-06A's 128 factory patches, one knob away.

junop1 is a pack for [open-field](https://github.com/LaP0573/open-field), on an OP-1 Field running **OS 1.7.3** (the original release, `1.7.3+0`).

| | |
| --- | --- |
| ![MAIN: pwm, env, cut and res, a chord held (three voice marks lit)](shots/junop1-main.png) | ![DCO: range, lfo, pwm and pwm mode](shots/junop1-dco.png) |
| ![VCF: hpf, env, lfo and kybd](shots/junop1-vcf.png) | ![ENV: a, d, s and r](shots/junop1-env.png) |
| ![LFO: rate, delay, wave and trig](shots/junop1-lfo.png) | ![MAIN with shift: sub, hpf, rate and PATCH, on 106 1-1 brass](shots/junop1-patch.png) |

These are the unit's screen with junop1 6 on it (the page is the same in 7), taken in an emulator that runs the unit's own firmware (OS 1.7.3).

## What it is

- **A Juno voice.** A saw and a pulse from one oscillator, the pulse's width by hand, by the LFO or by the envelope; a sub square an octave down; noise. The 106 mixes them as the 106 does; the 60 as the 60 does.
- **The filter.** A 4-pole low-pass with resonance (it self-oscillates at the top, on both sides), key follow, the envelope (either way up) and the LFO on its cutoff. Before it, the 106's high-pass section (its bass boost at 0) or the 60's simpler high-pass.
- **One envelope, as on a Juno.** One ADSR drives the filter and the VCA, with the Juno's own curves. The VCA follows the envelope or is a gate.
- **One LFO for every voice,** with its delayed fade-in and seven waves (tri, sqr, saw, ramp, sine, rand, rand2), free or started with each note.
- **Fitted to a JU-06A.** The cutoff's law, the envelope's times, the LFO's rates, the pulse width, the levels and the mix of each side were measured on a JU-06A and the tables were made from those measurements. Against the JU-06A's own recordings, held notes come within about 1.5 to 4 dB of spectral distance (brass 1.7, PWM stringer 2.6, strings 3.4, choir 4.2 on the 106 side; 1982 PWM Chorus 1.5, Mellow Piano 1.8, Strings 2 2.7, Piano 1 3.5 on the 60 side).
- **No chorus inside.** The Juno's chorus is an effect of its own on the OP-1 Field: add JUNEAUX (below).

## How to use it

1. Install junop1 (see Install).
2. On a synth sound, press shift and T1: the engine list. Pick `junop1`. Or open the sound list: junop1's 22 sounds are in the folder `junop1`.
3. T1 shows junop1's page. **Press T1 again to step through its sections:** MAIN, DCO, VCF, ENV and LFO. The five dots at the top right show where you are. A click of a knob goes back to MAIN.

Each knob has a column with two faders: the left one is its own value, the right one its value with shift.

| Section | Blue | Ochre | Grey | Orange |
| --- | --- | --- | --- | --- |
| MAIN | pwm | env (left of the middle: the envelope upside down) | cut | res |
| MAIN, shift | sub | hpf | rate | **PATCH** |
| DCO | range (16', 8', 4') | lfo (pitch) | pwm | pwm mode (man, lfo, env) |
| DCO, shift | saw | sqr | sub | noise |
| VCF | hpf | env | lfo | kybd |
| VCF, shift | cut | res | | |
| ENV | a | d | s | r |
| ENV, shift | vca (env or gate) | level | | |
| LFO | rate | delay | wave | trig |
| LFO, shift | model (106 or 60) | | | |

On MAIN the knobs are the unit's own knob values: TE's LFOs can move them and the unit saves them with the sound. On DCO to LFO the page takes the four knobs; those values are kept with the sound too (in a member of its own, written when the unit saves the sound).

**PATCH** (shift and the orange knob on MAIN) picks one of the JU-06A's 128 patches, one a detent, and sets every value from it. The line at the bottom names the patch: `60 1-1` to `60 8-8` are the JUNO-60 side, `106 1-1` to `106 8-8` the JUNO-106 side. Then shape it with the sections as you like and save the sound as always.

**The chorus.** Add **JUNEAUX** on T3: it is an effect of hasis's wagons ([hasis/field-packs-releases](https://github.com/hasis/field-packs-releases), also on open-field's install page). junop1's sounds come with T3's effect off; turn JUNEAUX on once a sound and save it.

junop1's sounds set T2 (the unit's envelope) to a plain gate, since junop1 has its own envelope. The unit's play modes (poly, mono, legato, unison), glide and bend work as on any engine; TE's unison detunes its stacked voices, where the JU-06A's does not.

## Install

You need open-field installed on the unit, on OS 1.7.3, with a base of level 10 or later. junop1 has run on the author's unit on base 50 (open-field release 0.32) and base 53 (0.35), and in the emulator on both.

- **By hand:** download `junop1.pack` from here, put the unit in disk mode, copy the file into the folder `packs`, leave disk mode and restart.
- **The install page**, once junop1 is listed there: open [the install page](https://lap0573.github.io/open-field/), tick **junop1** and apply.

At the first start junop1 writes its 22 sounds into the sound list (the folder `junop1`). It writes one line to the unit's log when its page is made.

If a pack ever acts up, hold the help key while you switch on: the unit starts without any packs, that one time.

## Going back

Delete `packs/junop1.pack` in disk mode (or untick it on the install page). Nothing of a sound is lost. With open-field still on the unit, a sound saved with junop1 stays silent and its T1 says junop1 is not on this unit, until junop1 is back. On a unit started without packs, it plays the unit's own engine `dsynth` with its knobs where they were. From base 53, the folder `junop1` leaves the sound list while junop1 is away.

## What was tried

- **On a unit:** the author's own OP-1 Field, with base 50 and then 53 and about 35 other packs. junop1 6 has run there since 2026-12-02 and has been played by ear. **junop1 7 (this file) has not run on a unit yet:** it changes only the JUNO-60 side at full resonance (its filter now self-oscillates there as the JU-06A's does, so 60 8-8 1982 Synth Drum and 60 8-6 1982 Space 3 play), and was tried in the emulator and on a computer. Of junop1 6 on the unit, one measured session: 22 minutes of chords with long releases through chroma and BEIGNET, 5.1 million renders: no switch-off, no fault, no exception. The tails were clean under heavy compression.
- **In an emulator** of the unit (the author's [op1emu](https://github.com/atticusmas/op1emu), running the unit's own firmware), with `junop1.pack` itself and the author's set of packs: the page and every section, PATCH both ways, the 22 sounds, a sound saved and loaded back, restarts, TE's unison and glide, the A/B against the JU-06A's recordings, and soaks of 30 minutes on the unit's timing (seeded chords of 1 to 6 notes, PATCH sweeps, the sections and their knobs, other engines and the drum between). `QA.md` has the details.
- **On a computer:** the voice through the very code the pack runs, bit for bit against the unit's compiler in a Blackfin simulator, under the sanitizers on all 128 patches.

## Known gaps

- **SOLO's return to a held note** (the JU-06A's mono key priority) is not measured yet; junop1 plays the unit's own mono and legato.
- **80s JU Lead** (106 6-2) is not matched yet: on the JU-06A it plays in UNISON with its delay on, and its upper harmonics are stronger than junop1's.
- **Faint aliasing on the highest notes.** The filter's drive runs at 44.1 kHz, so a note in the top octaves folds a few of its harmonics back down as faint tones that are not part of the note, 40 to 48 dB under it (on C8: 2,240, 6,426 and 10,612 Hz). The author could not hear them; running the filter at twice the rate would remove them at about 5,000 more cycles a voice.
- **The shipped sounds carry no effect.** A sound a pack writes cannot name a pack's effect, so JUNEAUX is not on them: add it on T3 and save.
- **The help screen** shows the help of the unit's own engine junop1 rides on, not junop1's.
- **The CPU on the unit:** junop1 declares 40,000 cycles a voice, the most an engine may declare. In the measured 22 minutes of chords, 0.013 % of its renders went over that (most of them up to about 52,000; one, once, 104,000). The base switches an engine off when eight renders in a second pass twice its declaration, or one passes 120,000 cycles; that never happened. A later version should bring the peak down.

## The patches

The JU-06A's 128 factory patches, Roland's, with their names, as other Juno emulations ship them. They are in `junop1/junop1_patches.h` as the JU-06A stores them; 22 of them are also written into the unit's sound list as junop1's sounds.

## Size

About 84 KB on the disk (`junop1.pack`, 83,717 bytes). 67,860 bytes of pack room (body 61,060 + lists 6,800) and 3,800 bytes of zeroed data. No working memory. The page's picture (15,761 bytes) waits behind the lists until the page is made.

## What it reads and writes of the firmware

Nothing directly. junop1 names no address of the unit's and changes no place of the firmware. It is a synth engine through the base's engine asks (level 9), its values kept with the sound (level 7) and read as heard (level 10), and its page through the base's pictures and text.

## Building

```bash
python -I build.py --open-field ../open-field
```

`BUILDING.md` has the rest: what the build needs, the sources, the page's picture and the checks.

## Credit

open-field, its base, its loader and its build tools are Faust's ([LaP0573/open-field](https://github.com/LaP0573/open-field), MIT). `build.py` is adapted from the build of Faust's [open-field-packs](https://github.com/LaP0573/open-field-packs) (MIT). JUNEAUX is hasis's. junop1's voice was written from measurements of a JU-06A and published descriptions of the Juno circuits; it carries no code of any other emulation.

## License

MIT: see [LICENSE](LICENSE). The patches are Roland's (above).

Not affiliated with Roland or Teenage Engineering. "Roland", "JUNO-60", "JUNO-106" and "JU-06A" are Roland's names, and "OP-1" and "OP-1 Field" are Teenage Engineering's, used here only to say what junop1 is modelled on and which instrument it runs on. No Teenage Engineering firmware, firmware bytes or unit files are in this repository or in `junop1.pack`. The page is line art of junop1's own in the unit's palette, with the unit's letters filled in on the unit. The screenshots in `shots/` are pictures of the unit's screen with junop1 on it.
