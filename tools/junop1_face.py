#!/usr/bin/env python3
"""junop1's page: a Juno's slider bank, in the unit's manner (thin light strokes on black, the knobs' colours, the
unit's own letters through text placeholders). Line art of ours; no picture of TE's engines.

  - the head: the engine's name, the patch (`106 1-5 moving strings`), the section and five dots for the sections;
  - eight faders, the four knobs' (left) and the four with shift (right), each a track with tick marks and a cap of
    its knob's colour that the code moves up and down (jt_cap<i>), its name under it (jt_lab<i>);
  - the dots under the row the knobs turn now (jt_row0 / jt_row1);
  - a line for the value just turned (jt_read), and the six voices as six small marks (jt_v<i>: dim, lit).

    python3 -I tools/junop1_face.py make         writes junop1/junop1.svg.make
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from faces import *          # noqa: F401,F403

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TRACK_TOP, TRACK_BOT = 62, 152          # a fader's travel: value 0 at the bottom (the code moves the cap up)
CAP_W, CAP_H = 20, 7
COL_X = [60, 180, 300, 420]                                  # a knob's column: its two faders, plain (left) and shift
FADER_X = [c - 18 for c in COL_X] + [c + 18 for c in COL_X]
SECTIONS = 5


def body():
    b = []
    b.append(holder('jt_title', 24, 10, LT))
    b.append(holder('jt_read', 116, 10, G))
    b.append(holder('jt_sec', 398, 10, LT))                       # set to the right, ending at the dots
    for i in range(SECTIONS):
        x = 412 + i * 11
        b.append(circle(x, 18, 2.2, DIM, filled=True))
        b.append(group('jt_dot%d' % i, circle(x, 18, 2.6, LT, filled=True)))
    b.append(line(24, 34, 456, 34, DIM))
    for c in COL_X[1:]:
        b.append(line(c - 60, 58, c - 60, 156, FAINT, 1.0))        # between the knobs' columns
    for i, x in enumerate(FADER_X):
        k = i & 3
        b.append(line(x, TRACK_TOP, x, TRACK_BOT, DIM, 1.3))
        for t in range(11):                                         # tick marks, every tenth, the middle and ends longer
            y = TRACK_BOT - t * (TRACK_BOT - TRACK_TOP) / 10.0
            w = 5 if t in (0, 5, 10) else 3
            side = -1 if i < 4 else 1
            x0 = x + side * (CAP_W / 2 + 3)
            b.append(line(x0, y, x0 + side * w, y, FAINT, 1.0))
        cap = (rect(x - CAP_W / 2, TRACK_BOT - CAP_H / 2, CAP_W, CAP_H, KNOB[k], filled=True, rx=1.5) +
               line(x - CAP_W / 2 + 3, TRACK_BOT, x + CAP_W / 2 - 3, TRACK_BOT, BG, 1.0))
        b.append(group('jt_cap%d' % i, cap))
    for k, c in enumerate(COL_X):
        b.append(holder('jt_lab%d' % k, c, 162, G))                 # centred on the column (op1f_text_set)
    for r in (0, 1):
        b.append(group('jt_row%d' % r, ''.join(circle(FADER_X[r * 4 + k], 186, 2.4, KNOB[k], filled=True) for k in range(4))))
    b.append(holder('jt_patch', 24, 194, LT))
    for v in range(6):
        x = 376 + v * 16
        b.append(group('jt_v%dd' % v, rect(x, 200, 10, 6, DIM, filled=True, rx=1)))
        b.append(group('jt_v%dl' % v, rect(x, 200, 10, 6, LT, filled=True, rx=1)))
    return ''.join(b)


if __name__ == '__main__':
    n = write_make(os.path.join(HERE, 'junop1', 'junop1.svg.make'), body())
    print('junop1.svg.make: %d bytes' % n)
