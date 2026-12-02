// junop1's envelope at a stolen voice (as cedar 4's test): a note ended and a new one begun in one block keeps the new
// note held; a note shorter than a block on a quiet voice ends after its first block. Mac only.
#include <cstdio>
#include "../junop1/junop1_dsp.h"
using namespace junop1;
int main() {
    int p[P_COUNT]; for (int i = 0; i < P_COUNT; ++i) p[i] = PATCH[64][i];   // 106 1-1 brass
    Lfo l = {0, 0, 1}; int out[FRAMES]; int fails = 0;
    Voice v = {};
    render(&v, 0, p, M106, &l, 8012044u, FRESH | BEGINS, out);
    for (int b = 0; b < 300; ++b) render(&v, 0, p, M106, &l, 8012044u, 0, out);
    render(&v, 0, p, M106, &l, 10093624u, BEGINS | ENDS, out);           // stolen: the old note off, a new one on
    for (int b = 0; b < 300; ++b) render(&v, 0, p, M106, &l, 10093624u, 0, out);
    if (!v.gate || v.env < (SUS[p[P_SUSTAIN]] >> 1)) { std::printf("FAIL: the stolen voice's new note was let go (gate %u env %d)\n", v.gate, v.env); ++fails; }
    Voice w = {};
    render(&w, 1, p, M106, &l, 8012044u, FRESH | BEGINS | ENDS, out);   // a note shorter than a block
    for (int b = 0; b < 3000; ++b) render(&w, 1, p, M106, &l, 8012044u, 0, out);
    if (w.gate || w.sounding) { std::printf("FAIL: a short note on a quiet voice stays on (gate %u sounding %u)\n", w.gate, w.sounding); ++fails; }
    std::printf("%d failed\n", fails);
    return fails != 0;
}
