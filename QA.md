# What was tested, and how

junop1 7 (`junop1.pack`, sha256 `f233609c6c41bd56d86175289d574de7b6e134bd2d1b76dbaaf93b74d4beb61b`). 7 changes only the JUNO-60 side at full resonance (PRM 226 and up): there its filter now self-oscillates as the JU-06A's does. Every other patch plays bit for bit as in 6, whose tests below still hold for them. The emulator is the author's [op1emu](https://github.com/atticusmas/op1emu), which runs the unit's own firmware (OS 1.7.3); the unit's files are the author's own and are not here.

## On a computer

- `tests/run_tests.sh`: the voice (`junop1/junop1_dsp.h`, the code the pack runs) under the address and undefined-behaviour sanitizers: 40 patches (both sides, every switch), six voices a chord, 240 blocks each, one checksum a patch held to `tests/checksums.txt`; the gate test (a stolen voice, a note shorter than a block). Earlier, the same voice under the sanitizers on all 128 patches with a six-note chord over two octaves: clean.
- **Bit for bit against the unit's compiler.** The same 40 patches built with the unit's compiler and flags (the low-pass pass in its hand-written assembly) and run in a Blackfin simulator give the same 40 checksums as the computer (7: checked again; two sums changed from 6, 60 8-4 and 8-8, the self-oscillating ones). Its cost there: 17.7 k cycles a render on average, 24.2 k at most (40,000 declared).
- **Against the JU-06A.** The pack's own output (from the emulator) of the JU-06A's phrases, held note and chord, against recordings of the same patches on the JU-06A, through a Juno chorus on both: spectral distance on a held note 1.5 to 4.2 dB (106 side: brass 1.7, PWM stringer 2.6, strings 3.4, choir 4.2; 60 side: 1982 PWM Chorus 1.5, Mellow Piano 1.8, Strings 2 2.7, Piano 1 3.5), levels within about 2 dB (3 dB on 1982 Synth Harp), attacks within 0.01 s. 80s JU Lead is not matched (README, Known gaps).

## In the emulator

**The soak of 7** (2026-12-02): three 10-minute parts on the unit's timing, each from the disk the part before left (a restart), seeded input (seed 5207), the author's set of 31 files on base 53, the same gestures as 6's soak below.

| Part | Unit time | junop1 renders | Most | Average | Over 40,000 | Exceptions, asserts | Fallbacks | Late blocks | OS heap first / last / least KiB |
| --- | --: | --: | --: | --: | --: | --- | --- | --: | --- |
| 1 | 625 s | 288,954 | 36,610 | 19,910 | 0 | 0 | 0 | 0 | 8,001 / 7,822 / 7,573 |
| 2 | 625 s | 369,494 | 37,833 | 17,368 | 0 | 0 | 0 | 0 | 7,998 / 7,757 / 7,701 |
| 3 | 623 s | 242,440 | 38,549 | 19,072 | 0 | 0 | 0 | 0 | 7,997 / 7,756 / 7,689 |

- The timing check (the unit's predicted rate of renders over the declaration): passed every part.
- The sound check (jumps, buzz, tails under +40 dB of compression, polarity flips, silence): jumps, buzz, tails and silence clean in every part (the worst tail floor after +40 dB: -53.3 dBFS, limit -52; 0 silent notes of 1,641). Parts 2 and 3 failed the flips check: 4 and 5 polarity flips, every one of them while the sampler sound on synth 6 was playing, none on junop1.
- The tails check was corrected on the way, with a test for each case: a tail now ends at a knob turn or a sound key (the tail after it is another sound: a PATCH turn or a switch to another synth sound had been read as grit), and its windows start after an instant cut (junop1's GATE amp mode cuts at once, as the JU-06A's does, measured: a click, not a floor). Grit before or after such a point still fails.
- **The JUNO-60 side's self-oscillation** (7's change): in the emulator, 60 8-8 1982 Synth Drum and 60 8-6 1982 Space 3 ring from a note's start, as the JU-06A's do; on the computer (bit for bit with the simulator) all five patches at full resonance (60 4-8, 8-4, 8-5, 8-6, 8-8) ring.

### Earlier: junop1 6

All runs with the author's set of packs (38 files on base 53 for the runs below, 31 to 34 files on base 50 for the earlier ones), on the unit's timing (`--timing unit`), with the sound captured and checked by an automatic sound check (hard jumps and block-edge steps, buzz at the audio block's rate, grit in the tails under +40 dB of compression, polarity flips, silence where notes were played).

**The soak of this file** (2026-12-02): three 10-minute parts, each starting from the disk the part before left (a restart), seeded input (`soakgen.py`, seed 5701): junop1 picked in TE's engine list (part 1), then chords of 1 to 6 notes held 0.15 to 4 s, PATCH sweeps both ways, the sections stepped and their knobs turned, the MAIN knobs, octaves, a sound saved and loaded back, and visits to the drum and to other synth sounds (another engine, the sampler) between.

| Part | Unit time | junop1 renders | Most | Average | Over 40,000 | Exceptions, asserts, faults of packs | Fallbacks | Late blocks | OS heap first / last / least KiB |
| --- | --: | --: | --: | --: | --: | --- | --- | --: | --- |
| 1 | 624 s | 304,081 | 37,489 | 19,809 | 0 | 0 | 0 | 0 | 7,781 / 7,225 / 7,055 |
| 2 | 624 s | 319,682 | 35,750 | 19,672 | 0 | 0 | 0 | 0 | 7,777 / 7,143 / 7,097 |
| 3 | 625 s | 276,566 | 35,801 | 18,387 | 0 | 0 | 0 | 0 | 7,777 / 7,409 / 7,182 |

- The timing check, which predicts the unit's rate of renders over the declaration from the emulator's, passed every part. junop1's frame call: about 25 ms once, when its page is made; well under 1 ms after that.
- The sound check on junop1's own notes (1,298 of them): no jumps, no buzz at the block rate, no grit in the tails (331 tails, the worst floor after +40 dB at -54.9 dBFS, limit -52), no polarity flips. 34 of its notes were silent, and each has its reason: 8 in part 1 on **60 8-8 1982 Synth Drum** (README, Known gaps), and 26 in part 3 after the random gestures had switched off every source of 106 2-7 Electric Piano 1 (its square, its only oscillator, turned off on DCO), as a Juno would be silent too, until the next PATCH.
- The whole-run sound check counts every note played, and failed each part on silence: most of the silent notes were the drum's, on the emulator's own drum kit (drumchop's analysis of it found 0 onsets: a stand-in sample with almost no sound), and junop1's above. The other synth sounds' notes: none silent.

- **The page's five sections** (`shots/`): junop1 picked in TE's engine list, T1 through MAIN, DCO, VCF, ENV and LFO, a knob turned on each, PATCH with shift. Every word on the page checked on the shots: none cut off or covered.
- **Chords held over junop1's gestures:** four rounds of a four-note chord held while PATCH turns and the sections step, notes added and let go over the held ones: no fault, the sound check clean (4 tails, the worst floor after +40 dB at -65.4 dBFS, limit -52). The run also tried to switch TE's play mode between rounds; its shots do not show that the mode changed, so it counts as poly only. TE's unison and glide were tried on junop1 earlier: TE's unison detunes its stacked voices (the JU-06A's does not) and is about 5.7 dB louder; TE's glide is an exponential approach, like the Juno's.
- **Earlier soaks of the same voice** (versions 4 to 6, the same seeded input; 3 x 10 minutes each, restarts between): all RUN-OK, no exception, assert or late block. In 90 minutes of version 4 to 6, three single renders went over 40,000 (46.6 k, 72.4 k, 78.7 k), one each in a soak whose average was 14 to 19 k.
- A sound saved with junop1 carries the member `junop1` (37 values) and `op1f_engine: junop1`; the slot plays junop1 again after each restart.

## On a unit

junop1 7 runs on the author's unit and plays and sounds right. The measured session below is of junop1 6, which differs from 7 only on the JUNO-60 side at full resonance.

The author's own OP-1 Field, from 2026-12-02 00:05, with junop1 6 byte for byte (installed through open-field's door and read back), on base 50 and then base 53, with about 35 other packs:

- played by ear since then;
- one measured session of 22 minutes (chords struck short or held 3 s, each with 9 s of release; patch 106 1-1 brass; chroma on the sound, BEIGNET twice on the master): 5,117,441 renders, mean 5,910 cycles, 653 over the declared 40,000 (0.013 %) in 176 of 288 periods, the period's most usually 47 to 52 k, one render of 104,391 once. No engine switched off, nothing handed off, no exception, assert or fault. The sound, captured from the unit's USB audio: the tails clean under +40 dB of compression.

The over count is under open-field's line for switching an engine off by far (eight renders in a second over 80,000, or one over 120,000), but it says the peak should come down: a later version will work on it.
