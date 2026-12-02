#!/usr/bin/env python3
"""What junop1's page is drawn with (tools/junop1_face.py uses these).

The page is a picture of junop1's own, `op1f picture 2`: the opening and the closing of the unit's own tempo.svg (named
by its size and CRC-32, put together on the unit from its own file) around a drawing of junop1's, with:
  - text placeholders (a group holding one upright stroke: the firmware sets its own letters there, in the stroke's
    colour, through op1f_text), so every word on the page is in the unit's letters;
  - groups the pack shows and hides at each frame (op1f_show) for what moves;
  - line art in the Field's palette: thin light strokes on black, each knob's part in its knob's colour.
Elements and attributes as the unit's own pictures have them. Standard library only.
"""
import re
from pathlib import Path

# The Field's palette, as the unit's own pages and the effect train draw: the four knobs, the greys, the background.
KNOB = ['#3C6087', '#8A653C', '#A2A4A6', '#CC1F00']      # blue, ochre, grey, red
G, LT, DIM, FAINT, BG = '#A2A4A6', '#CDD0C2', '#5B6670', '#373D42', '#000005'   # each one the known-good pictures use
TEMPO = b'from tempo.svg 43996 eb050950'                   # the unit's tempo.svg: its opening (371 bytes) and closing (7)


def f1(v):
    return ('%.1f' % v).rstrip('0').rstrip('.')


def holder(gid, x, y, colour):
    """A text's place, its top-left at (x, y), its letters in `colour` (the firmware's, about 15 px tall)."""
    return '<g id="%s"><path fill="none" stroke="%s" stroke-width="1.3" stroke-linecap="square" d="M%d,%dV%d"/></g>' % (gid, colour, x, y + 15, y)


def stroke(c, w=1.3, cap='round'):
    return 'fill="none" stroke="%s" stroke-width="%s" stroke-linecap="%s" stroke-linejoin="round"' % (c, f1(w), cap)


def circle(cx, cy, r, c, w=1.3, filled=False):
    if filled:
        return '<circle fill="%s" cx="%s" cy="%s" r="%s"/>' % (c, f1(cx), f1(cy), f1(r))
    return '<circle %s cx="%s" cy="%s" r="%s"/>' % (stroke(c, w), f1(cx), f1(cy), f1(r))


def rect(x, y, w, h, c, sw=1.0, filled=False, rx=0):
    corner = ' rx="%s"' % f1(rx) if rx else ''
    if filled:
        return '<rect fill="%s" x="%s" y="%s" width="%s" height="%s"%s/>' % (c, f1(x), f1(y), f1(w), f1(h), corner)
    return '<rect fill="none" stroke="%s" stroke-width="%s" x="%s" y="%s" width="%s" height="%s"%s/>' % (c, f1(sw), f1(x), f1(y), f1(w), f1(h), corner)


def line(x1, y1, x2, y2, c, w=1.3):
    return '<line fill="none" stroke="%s" stroke-width="%s" stroke-linecap="round" x1="%s" y1="%s" x2="%s" y2="%s"/>' % (c, f1(w), f1(x1), f1(y1), f1(x2), f1(y2))


def group(gid, inner):
    return '<g id="%s">%s</g>' % (gid, inner if isinstance(inner, str) else ''.join(inner))


def tidy_paths(body):
    """Every path's d as the unit's own pictures write it: no space before a command letter."""
    return re.sub(r' d="([^"]*)"', lambda m: ' d="%s"' % re.sub(r'\s+([A-Za-z])', r'\1', m.group(1)), body)


def wrap(body):
    """The picture's instructions: the unit's tempo.svg's opening, our drawing, its closing."""
    if isinstance(body, str):
        body = tidy_paths(body)
    b = body.encode() if isinstance(body, str) else body
    return b'op1f picture 2\nsize %d\n' % (371 + len(b) + 7) + TEMPO + b'\nc 0 0 371\na %d\n' % len(b) + b + b'\nc 0 43989 7\n'


def write_make(path_out, body):
    data = wrap(body)
    Path(path_out).write_bytes(data)
    return len(data)
