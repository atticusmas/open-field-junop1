# Building junop1

junop1 is built the way any pack by anyone is built: with open-field's own tools, linker scripts, the base's card header and open-field's profile of OS 1.7.3, and nothing else of open-field. `open-field.json` names the commit of open-field they are taken from. junop1 changes no place of the firmware, so it has no table of places. The build needs no firmware file and reads none.

## What you need

- A checkout of [open-field](https://github.com/LaP0573/open-field) that has the commit `open-field.json` names (`25caaab406da7d3ea96a781cd769f8badddcbb86`, on open-field's `main`). It does not have to stand at that commit: the build takes the files out of the checkout's history with `git archive`.
- The toolchain in that checkout's folder `open-xy/`. open-field's [docs/build.md](https://github.com/LaP0573/open-field/blob/main/docs/build.md) says how to get it. Or name another folder with `--open-xy`.
- Python 3.10 or later. The build uses the standard library only.

## Build

From this repository's folder, with open-field cloned beside it:

```bash
python -I build.py --open-field ../open-field
```

It builds into `out/` (the folder must be new or empty; name another with `--out`), and prints:

```
the same  junop1.pack    83717 bytes  f233609c6c41bd56d86175289d574de7b6e134bd2d1b76dbaaf93b74d4beb61b
room: 67860 bytes of pack room (body 61060 + lists 6800)
```

`the same` means the file came out byte for byte as `built.json` keeps it, and as `junop1.pack` at the top of this repository is. It answers 0 then, 1 when the file differs, and 2 when it could not build. The full log of each step is `out/build.log`. After a change to the sources, `--update` writes `built.json` and `junop1.pack` anew.

The build makes the directory of pictures (`junop1/junop1_pictures.s`) and the card (`junop1/junop1_card.s`) again from `junop1/recipe.json` and stops when either differs from the file kept here.

## The sources

| File | What |
| --- | --- |
| `junop1/junop1_dsp.h` | The voice: one Juno voice's block, in whole numbers only. The same file is compiled into the pack and into the checks on a computer |
| `junop1/junop1_frames.s` | The low-pass pass in hand-written assembly, bit for bit the C in `junop1_dsp.h` |
| `junop1/junop1.cpp` | The render's glue, the values kept with a sound (the member `junop1`), the input (T1, the section knobs, PATCH) and the page |
| `junop1/junop1_tables.h` | The voice's tables (cutoff, envelope, LFO, levels, the saturation), made from measurements of the author's JU-06A by a generator that is not here |
| `junop1/junop1_patches.h` | The JU-06A's 128 factory patches, as the unit stores them, and their names |
| `junop1/recipe.json`, `junop1/sounds/*.json` | The card and the 22 sounds the pack writes into the unit's sound list |
| `junop1/junop1.svg.make` | The page's picture (below) |

The measurements, the recordings they came from and the generator of the tables are not in this repository. The tables are the numbers the pack carries; edit them only with care, and run the checks below after.

## The page's picture

`junop1/junop1.svg.make` holds picture instructions: the unit puts the page together from the opening and the closing of its own `tempo.svg` (named by its size and CRC-32) around a drawing of junop1's own: the faders, their tick marks and caps, the dots, in the unit's palette, and every word a text placeholder that the unit fills in with its own letters. The file carries no byte of the unit's pictures or letters. `tools/junop1_face.py` makes it (with `tools/faces.py`, standard library only):

```bash
python3 -I tools/junop1_face.py make
```

It writes `junop1/junop1.svg.make` anew; the file kept here is what it writes.

## Checks on a computer

```bash
sh tests/run_tests.sh
```

Under the address and undefined-behaviour sanitizers:

- `sim_junop1` plays 40 of the patches (both sides, every switch), six voices a chord, 240 blocks each, through `junop1/junop1_dsp.h`, and holds one checksum a patch to `tests/checksums.txt`. Built for a Blackfin simulator with the unit's compiler and flags, the same file gives the same 40 checksums (that build needs a simulator harness that is not here).
- `gate_test` holds the envelope at a stolen voice and at a note shorter than a block.

Both need a C++17 compiler and nothing else.
