// junop1's voice through the code the pack runs (junop1/junop1_dsp.h): 40 patches (all 14 sounds, both sides, every
// switch), six voices a chord, block by block in the unit's order with the shared LFO ticked once a block, a note
// let go at block 160 of 240. Prints a checksum a patch and the cycles. Built for the Blackfin simulator (the packs'
// flags) and for the Mac (-DON_MAC); the two must print the same checksums.
#ifdef ON_MAC
#include <cstdio>
#define PUTS(s) std::fputs(s, stdout)
#define PUTU(v) std::printf("%u", (unsigned)(v))
static unsigned cycles() { return 0; }
#else
#include "simio.h"
#define PUTS(s) sim_puts(s)
#define PUTU(v) sim_putu(v)
static unsigned cycles() { return sim_cycles(); }
#endif
#include "../junop1/junop1_dsp.h"
using namespace junop1;
static u32 crc_table[256];
static void crc_init() { for (u32 i = 0; i < 256; ++i) { u32 c = i; for (int k = 0; k < 8; ++k) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; crc_table[i] = c; } }
static u32 crc(u32 c, const int* w, u32 n) { const unsigned char* b = (const unsigned char*)w; c = ~c; for (u32 i = 0; i < n * 4; ++i) c = crc_table[(c ^ b[i]) & 255] ^ (c >> 8); return ~c; }
static Voice voices[VOICES];
static int out[FRAMES];
// PRM numbers 1..128: the 14 sounds, then patches with the other switches (60 side, GATE, TRIG, waves, ENV PWM, 4', noise, self-oscillation)
static const int PATCHES[40] = {69, 119, 71, 65, 66, 82, 113, 115, 107, 123, 80, 68, 96, 98,
                                1, 2, 5, 7, 9, 10, 13, 19, 21, 33, 37, 47, 58, 60, 64, 77, 93, 94, 106, 111, 124, 125, 126, 127, 128, 34};
static const u32 STEPS[6] = {4006022u, 8012044u, 10093624u, 12002930u, 16024088u, 40389480u};   // C2 C3 E3 G3 C4 a high note
int main() {
    crc_init();
    u32 most = 0, renders = 0, sum_hi = 0, sum_lo = 0;
    for (int pi = 0; pi < 40; ++pi) {
        const int pat = PATCHES[pi] - 1;
        int p[P_COUNT];
        for (int i = 0; i < P_COUNT; ++i) p[i] = PATCH[pat][i];
        if (!p[P_ENV_POLARITY]) p[P_ENV_MOD] = -p[P_ENV_MOD];
        if (!p[P_SUB_SW]) p[P_SUB_LEVEL] = 0;
        const int model = pat < 64 ? M60 : M106;
        Lfo lfo = {0, 0, 0x1234567u};
        u32 c = 0;
        for (u32 b = 0; b < 240; ++b) {
            lfo_tick(&lfo, p);
            for (u32 v = 0; v < (u32)VOICES; ++v) {
                u32 ev = b == 0 ? (u32)(FRESH | BEGINS) : b == 160 ? (u32)ENDS : 0u;
                u32 t0 = cycles();
                render(&voices[v], v, p, model, &lfo, STEPS[v], ev, out);
                u32 t = cycles() - t0;
                if (t > most) most = t;
                sum_lo += t; if (sum_lo >= 1000000u) { sum_lo -= 1000000u; ++sum_hi; }
                ++renders;
                c = crc(c, out, FRAMES);
            }
        }
        PUTS("patch "); PUTU(PATCHES[pi]); PUTS(" crc "); PUTU(c); PUTS("\n");
    }
    PUTS("renders "); PUTU(renders); PUTS(" cycles (millions) "); PUTU(sum_hi); PUTS(" most a render "); PUTU(most); PUTS("\n");
    return 0;
}
