// junop1's sound: one Juno voice's block, in whole numbers only, fitted to a JU-06A. This file is compiled
// into the pack for the unit and, as it stands, into the checks on a computer, so what a computer renders is what the
// unit plays, sample for sample.
//
// The unit's rules for an engine's render hold here: no floating point, no division in the frames (udiv below is
// shifts and subtractions, twice a block), no 64-bit multiply, no library, no signed overflow.
//
// One voice: one DCO phase giving a saw, a comparator pulse (MAN, LFO or ENV width), a sub square an octave down and
// noise, mixed as the 106 mixes them; a 4-pole low-pass (four TPT one-poles, a feedback solved once a block, a
// saturation on the input sum) with key follow, the envelope, the LFO and resonance; the VCA (the square of the
// envelope, or a gate); then the HPF section (the 106's bass shelf at 0, a 2-pole high-pass above). One ADSR drives
// filter and VCA, as on a Juno; the unit's own envelope (T2) is set to a gate by junop1's sounds. One LFO for all
// voices, with a delayed fade-in a voice. Audio inside the voice is Q12 (a saw's peak = 4096); the filter's states
// carry 15 bits more (Q27).
//
// Clean-room: written from measurements of a JU-06A (both sides) and published circuit descriptions; no code of any
// other emulation.
#ifndef JUNOP1_DSP_H
#define JUNOP1_DSP_H
#include "junop1_tables.h"
#include "junop1_patches.h"

namespace junop1 {

typedef unsigned int u32;

enum { FRAMES = 128, HALF = FRAMES / 2, VOICES = 6, BEGINS = 1, ENDS = 2, FRESH = 4 };
enum { ONE_Q30 = 1 << 30 };
// The model: 0 the JUNO-106, 1 the JUNO-60 (its laws assumed until measured: junop1_tables.h says which).
enum { M106 = 0, M60 = 1 };

struct Voice {
    u32 ph;                     // the DCO's phase, a cycle being 2^32
    u32 flip;                   // the sub's flip-flop (0 or 1)
    int s1, s2, s3, s4;         // the low-pass's four states, Q27
    int sh, h1, h2;             // the shelf's low-pass and the high-pass's two, Q27
    int env;                    // E, Q30
    int amp;                    // the VCA's gain at the last block's end, Q30 (6; Q15 before)
    int g, d;                   // the low-pass's G (Q31) and its feedback's divisor (Q15) at the last block's end
    u32 gate, sounding, attack;
    u32 rng;
    u32 blocks;                 // blocks since the note began (the LFO's fade-in)
    int fade;                   // the LFO's fade-in, Q15
    u32 lfo_ph; int lfo_held;   // a voice's own LFO, for TRIG on
    int level;                  // the last block's loudest output, Q12, for the page
    int hist[5];                // the DCO's last five frames (88,200), for the halfband
};

// The one LFO all voices share (TRIG off): advanced once a block by the glue (lfo_tick).
struct Lfo { u32 ph; int held; u32 rng; };

static inline u32 udiv(u32 n, u32 d) {          // n / d by shifts and subtractions; d not 0
    u32 q = 0, r = 0;
    for (int i = 31; i >= 0; --i) {
        r = (r << 1) | ((n >> i) & 1u);
        if (r >= d) { r -= d; q |= 1u << i; }
    }
    return q;
}

static inline int log2_q8(u32 x) {              // log2 in Q8: the top bit's place and eight bits more as a fraction
    if (!x) return 0;
    int p = 31;
    while (!(x & 0x80000000u)) { x <<= 1; --p; }
    return p * 256 + (int)((x >> 23) & 255u);
}

static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline u32 next(u32 r) { return r * 1664525u + 1013904223u; }

// x times a fraction d (Q31, 0 .. 2^31 - 1), for |x| < 2^30: two 16 x 16-ish products, no 64-bit multiply.
static inline int mul31(int x, u32 d) {
    int neg = x < 0;
    u32 a = neg ? (u32)(-x) : (u32)x;
    u32 hi = (a >> 15) * (d >> 16);                       // < 2^15 x 2^15
    u32 lo = ((a >> 15) * (d & 0xffffu)) >> 16;           // < 2^15 x 2^16 >> 16
    u32 r = (hi + lo) + ((((a & 0x7fffu) * (d >> 16)) >> 15));
    return neg ? -(int)r : (int)r;
}

// polyBLEP: phase / step in Q15 (worked out once a block: 2^30 / step's top bits).
struct Blep { u32 sh, inv; };
static inline Blep blep_for(u32 step) {
    Blep b;
    b.sh = 0;
    while ((step >> b.sh) >= 65536u) ++b.sh;
    u32 s = step >> b.sh;
    b.inv = s ? udiv(1u << 30, s) : 0u;
    return b;
}
// The smoothing a step of +2 needs, Q15 (0 .. 32768): (1 - t)^2 with t = how far the phase is from the edge, in steps.
static inline int blep_res(u32 dist, Blep b) {
    int d = 32768 - (int)(((dist >> b.sh) * b.inv) >> 15);
    if (d < 0) d = 0;
    return (d * d) >> 15;
}
// A saw, Q15, its jump at the phase's wrap smoothed.
static inline int saw(u32 ph, u32 step, Blep b) {
    int n = (int)(ph >> 16) - 32768;
    if (__builtin_expect(ph < step, 0)) n += blep_res(ph, b);
    else if (__builtin_expect(0u - ph < step, 0)) n -= blep_res(0u - ph, b);
    return n;
}

static inline int coefficient(int oct) {        // the low-pass's G, Q15, at Q8 octaves above 8 Hz
    oct = clampi(oct, 0, OCT_MOST_Q8);
    int i = oct >> 4, f = oct & 15;
    return G_Q15[i] + (((G_Q15[i + 1] - G_Q15[i]) * f) >> 4);
}

static inline int sat(int u) {                  // SAT x tanh(u / SAT), Q12, from the table (4,097 points, a straight line between)
    const int x = clampi(u, -32767, 32767) + 32768, i = x >> 4;
    return TANH_Q12[i] + (((TANH_Q12[i + 1] - TANH_Q12[i]) * (x & 15)) >> 4);
}

static inline u32 exp2_step(u32 step, int oct16) {   // step x 2^(oct16 / 65536), |oct16| < 65536
    int whole = 0;
    if (oct16 < 0) { oct16 += 65536; whole = -1; }
    int i = oct16 >> 8, f = oct16 & 255;
    u32 m = EXP2_Q14[i] + (((EXP2_Q14[i + 1] - EXP2_Q14[i]) * f) >> 8);   // Q14, 16384 .. 32768
    u32 r = (step >> 14) * m + (((step & 16383u) * m) >> 14);
    return whole < 0 ? r >> 1 : r;
}

// The LFO's value, Q15, from its phase.
static inline int lfo_wave(u32 ph, int wave, int held) {
    int u = (int)(ph >> 16);                                   // 0 .. 65535
    switch (wave) {
    case 1: return ph < 0x80000000u ? 32767 : -32767;          // square
    case 2: return u - 32768;                                  // saw up
    case 3: return 32767 - u;                                  // saw down
    case 4: {                                                  // sine, as two parabolas
        int x = u & 32767, y = (x * (32768 - x)) >> 13;
        if (y > 32767) y = 32767;
        return u & 32768 ? -y : y;
    }
    case 5: case 6: return held;                               // random: held a cycle
    default: return (u < 32768 ? u : 65535 - u) * 2 - 32767;   // triangle
    }
}

static inline void lfo_tick(Lfo* l, const int* p) {
    u32 inc = LFO_INC[clampi(p[P_LFO_RATE], 0, 255)];
    u32 before = l->ph;
    l->ph += inc;
    if (l->ph < before) { l->rng = next(l->rng); l->held = (int)(l->rng >> 16) - 32768; }
}

struct VoiceIo { u32 ph, flip, rng; };
static int half[64];                                      // the 44,100 frames of the voice being rendered (one at a time)

// Pass 1: the DCO, Q12, into out: the saw, the pulse (two saws apart: high for ph < duty), the sub (a flip-flop at
// sub_at of the cycle, its edges smoothed as the saw's), each at its weight (Q14, the input gain in it).
template <int SQR>
static inline void dco(VoiceIo* io, u32 st, Blep b, u32 off, int wsaw, int wsqr, int* out) {
    u32 ph = io->ph;
    for (u32 n = 0; n < (u32)FRAMES; ++n) {
        const int s0 = saw(ph, st, b);
        int x = ((s0 >> 3) * wsaw) >> 14;
        if (SQR) x += (((saw(ph + off, st, b) - s0) >> 3) * wsqr) >> 14;
        ph += st;
        out[n] = x;
    }
}
// The sub, a pass of its own at 44,100 (its own phase from the block's start: the DCO's, two of its steps a frame;
// a square an octave down has little above the rate's half): added into half after the halfband.
static inline void sub_pass(VoiceIo* io, u32 st, Blep b, u32 sub_at, int sub, int* out) {
    u32 ph = io->ph, flip = io->flip;
    for (u32 n = 0; n < (u32)HALF; ++n) {
        const u32 sp = ph - sub_at;
        const int sg = (int)(flip << 1) - 1;              // +1 / -1
        int r = 0;
        const u32 near = sp < st ? sp : 0u - sp;          // the distance to the flip, before or after it
        if (__builtin_expect(near < st, 0)) r = blep_res(near, b);
        out[n] += (((sg * (32767 - r)) >> 3) * sub) >> 14;
        flip ^= (u32)(((ph + st) - sub_at) < sp);
        ph += st;
    }
    io->flip = flip;
}

// Pass 1b: 88,200 to 44,100, a 7-tap halfband (1/2 at the centre, 9/32 at +-1, -1/32 at +-3), centred on frame 2n - 2:
// out's 128 frames into half's 64. The voice keeps the block's last five frames for the next (hist).
static inline int hb(int xm3, int xm1, int x0, int xp1, int xp3) { return (16384 * x0 + 9216 * (xm1 + xp1) - 1024 * (xm3 + xp3)) >> 15; }
static inline void decimate(Voice* v, const int* x, int* half) {
    const int* h = v->hist;                               // x[-5] .. x[-1]
    half[0] = hb(h[0], h[2], h[3], h[4], x[1]);           // centre x[-2]
    half[1] = hb(h[2], h[4], x[0], x[1], x[3]);           // centre x[0]
    half[2] = hb(h[4], x[1], x[2], x[3], x[5]);           // centre x[2]
    for (u32 n = 3; n < (u32)HALF; ++n) {
        const int* c = x + 2 * n - 2;
        half[n] = hb(c[-3], c[-1], c[0], c[1], c[3]);
    }
    for (int k = 0; k < 5; ++k) v->hist[k] = x[FRAMES - 5 + k];
}

// Pass 2: the low-pass in place: the feedback (S A + x B) >> 12 through the saturation, then four TPT one-poles.
#ifdef __bfin__
// junop1 4: the same pass in assembly (junop1_frames.s), bit for bit the C below.
struct FiltA { int* buf; int s1, s2, s3, s4, g, dg, A, B; const short* tanh; };
static_assert(__builtin_offsetof(FiltA, s1) == 4 && __builtin_offsetof(FiltA, g) == 20 && __builtin_offsetof(FiltA, dg) == 24 &&
              __builtin_offsetof(FiltA, tanh) == 36, "junop1_frames.s reads these places");
extern "C" void junop1_filter_a(FiltA* f);
#endif
static inline void filter(Voice* v, int* buf, int g, int dg, int A, int B) {
#ifdef __bfin__
    {
        FiltA f = {buf, v->s1, v->s2, v->s3, v->s4, g, dg, A, B, TANH_Q12};
        junop1_filter_a(&f);
        v->s1 = f.s1; v->s2 = f.s2; v->s3 = f.s3; v->s4 = f.s4;
        return;
    }
#endif
    int s1 = v->s1, s2 = v->s2, s3 = v->s3, s4 = v->s4;
    for (u32 n = 0; n < (u32)HALF; ++n) {
        const int G = g >> 16;
        int t = s2 + (s1 >> 15) * G;
        t = s3 + (t >> 15) * G;
        t = s4 + (t >> 15) * G;
        const int S = (t >> 15) * (32768 - G);            // Q27
        const int x = buf[n];
        const int u = sat(x - (((S >> 15) * A + x * B) >> 12));
        int w = (u - (s1 >> 15)) * G; int y = s1 + w; s1 = y + w;
        w = ((y >> 15) - (s2 >> 15)) * G; y = s2 + w; s2 = y + w;
        w = ((y >> 15) - (s3 >> 15)) * G; y = s3 + w; s3 = y + w;
        w = ((y >> 15) - (s4 >> 15)) * G; y = s4 + w; s4 = y + w;
        buf[n] = y >> 15;
        g += dg;
    }
    v->s1 = s1; v->s2 = s2; v->s3 = s3; v->s4 = s4;
}

// Pass 3: the HPF section (the 106's shelf and 2-pole high-pass, the 60's 1-pole high-pass) and the VCA, at 44,100
// from half; the output in Q31 at 88,200 into out, each frame held for two; answers the loudest, Q12.
// junop1 6: the VCA comes last and in full precision: its gain is Q30 (ramped through the block in Q30, so a release's
// small drop no longer rounds to a step a frame and back at each block: in 5 and before that made a 689 Hz sawtooth on
// every tail, and below about 64 the gain went negative inside a block), the product Q12 x Q30 taken in two halves (no
// 64-bit multiply) to Q20, and Q31 only at the end: a tail fades into the core's own words with no floor. The shelf and
// the high-pass, linear and still, run before it on the voice at its full level (in 5 they ran after the VCA, on a
// Q12 signal: a fixed floor near -82 dBFS, heard as grit under a compressor).
static inline int mulq15(int x, int g) { return ((x >> 15) * g) + (((x & 0x7fff) * g) >> 15); }
template <int SHELF, int HP>
static inline int output_t(Voice* v, const int* buf, int* out, int amp, int damp, int shelf, int hg) {
    int sh = v->sh, h1 = v->h1, h2 = v->h2, loud = 0;
    for (u32 n = 0; n < (u32)HALF; ++n) {
        int x = buf[n];                                   // Q12, the voice at its own level
        if (SHELF) { int w = (x - (sh >> 15)) * SHELF_G; int l = sh + w; sh = l + w; x += ((l >> 15) * shelf) >> 12; }
        if (HP) {                                         // HP 2: the 106's 2-pole; HP 1: the 60's 1-pole (measured)
            int w = (x - (h1 >> 15)) * hg; int l = h1 + w; h1 = l + w; x -= l >> 15;
            if (HP == 2) { w = (x - (h2 >> 15)) * hg; l = h2 + w; h2 = l + w; x -= l >> 15; }
        }
        x = clampi(x, -32767, 32767);
        int o = ((x * (amp >> 15)) >> 7) + ((x * (amp & 0x7fff)) >> 22);   // Q12 x Q30 -> Q20
        amp += damp;
        o = clampi(o, -3481600, 3481600);                 // 13,600 in Q12
        const int m = (o < 0 ? -o : o) >> 8;
        if (m > loud) loud = m;
        out[2 * n] = out[2 * n + 1] = (o >> 3) * 4915;    // Q20 to Q31 at 0.3: a saw's peak at -10.5 dBFS
    }
    v->sh = sh; v->h1 = h1; v->h2 = h2;
    return loud;
}
static inline int output(Voice* v, const int* buf, int* out, int amp, int damp, int shelf, int hg, int m60) {
    if (m60) { v->sh = 0; return hg ? output_t<0, 1>(v, buf, out, amp, damp, shelf, hg) : output_t<0, 0>(v, buf, out, amp, damp, shelf, hg); }
    if (shelf) return hg ? output_t<1, 2>(v, buf, out, amp, damp, shelf, hg) : output_t<1, 0>(v, buf, out, amp, damp, shelf, hg);
    v->sh = 0;                                            // the shelf's state, unused while it is flat
    return hg ? output_t<0, 2>(v, buf, out, amp, damp, shelf, hg) : output_t<0, 0>(v, buf, out, amp, damp, shelf, hg);
}

// One voice's block. p: the sound's 36 values (PATCH's order, 0..255 as the PRM files hold them, ENV POLARITY folded
// into a signed ENV MOD by the glue: -255..255), model 0/1, step the unit's pitch (glide and bend in it).
static void render(Voice* v, u32 voice, const int* p, int model, const Lfo* shared, u32 step, u32 events, int* out) {
    if (events & (u32)FRESH) {
        v->ph = voice * 0x2aaaaaaau; v->flip = 0;
        v->s1 = v->s2 = v->s3 = v->s4 = v->sh = v->h1 = v->h2 = 0;
        v->env = 0; v->amp = 0; v->g = -1; v->d = 32767;
        v->gate = v->sounding = v->attack = 0;
        v->rng = 0x9e3779b9u * (voice + 1u);
        v->blocks = 0; v->fade = 0; v->lfo_ph = 0; v->lfo_held = 0; v->level = 0;
        for (int i = 0; i < 5; ++i) v->hist[i] = 0;
    }
    const u32 held = v->gate;
    if (events & (u32)BEGINS) {
        v->gate = 1; v->sounding = 1; v->attack = 1; v->blocks = 0; v->fade = 0;
        if (p[P_LFO_TRIG]) { v->lfo_ph = 0; }
    }
    if ((events & (u32)ENDS) && !(events & (u32)BEGINS)) v->gate = 0;
    if (!v->sounding) {
        for (u32 k = 0; k < (u32)FRAMES; ++k) out[k] = 0;
        v->level = 0;
        return;
    }
    const int m60 = model == M60;
    // ---- the envelope E, once a block (the 106 works it out every 4.2 ms; this every 1.45)
    int e0 = v->env, e1;
    if (v->gate && v->attack) {
        const u32 a = (m60 ? ATT_60 : ATT)[clampi(p[P_ATTACK], 0, 255)];
        if (m60) e1 = e0 + mul31(ONE_Q30 - e0, a) + mul31(ONE_Q30, a);   // the 60: toward 2.0, stopping at 1.0 (measured)
        else e1 = e0 + mul31((int)1181116006 - e0, a);    // the 106: toward 1.1 (Q30), stopping at 1.0
        if (e1 >= ONE_Q30) { e1 = ONE_Q30; v->attack = 0; }
    } else if (v->gate) {
        const int s = (m60 ? SUS_60 : SUS)[clampi(p[P_SUSTAIN], 0, 255)];
        e1 = s + mul31(e0 - s, (m60 ? DEC_60 : DEC)[clampi(p[P_DECAY], 0, 255)]);
    } else {
        e1 = mul31(e0, (m60 ? REL_60 : REL)[clampi(p[P_RELEASE], 0, 255)]);
    }
    if ((events & (u32)BEGINS) && (events & (u32)ENDS) && !held) v->gate = 0;   // a note shorter than a block
    v->env = e1;
    // the VCA: E squared (ENV), or the gate (GATE: at once, a block's ramp)
    const int gatemode = p[P_AMP_MODE] == 0;
    const int e15 = e1 >> 15;
    const int a1 = gatemode ? (v->gate ? 0x3fffffff : 0) : m60 ? (e1 > 0x3fffffff ? 0x3fffffff : e1) : e15 * e15;   // Q30; the 60's VCA follows E
    const int a0 = v->amp;
    v->amp = a1;
    if (!v->gate && a0 < 1100 && a1 < 1100) {           // released and under -120 dB: nothing more to render
        for (u32 k = 0; k < (u32)FRAMES; ++k) out[k] = 0;
        v->sounding = 0; v->level = 0;
        return;
    }
    // ---- the LFO: the shared one, or the voice's own (TRIG), faded in after its delay
    int lfo;
    if (p[P_LFO_TRIG]) {
        u32 before = v->lfo_ph;
        v->lfo_ph += LFO_INC[clampi(p[P_LFO_RATE], 0, 255)];
        if (v->lfo_ph < before) { v->rng = next(v->rng); v->lfo_held = (int)(v->rng >> 16) - 32768; }
        lfo = lfo_wave(v->lfo_ph, p[P_LFO_WAVE], v->lfo_held);
    } else {
        lfo = lfo_wave(shared->ph, p[P_LFO_WAVE], shared->held);
    }
    {
        const int dl = clampi(p[P_LFO_DELAY_TIME], 0, 255);
        if (v->blocks >= (m60 ? LFO_HOLD_60 : LFO_HOLD)[dl]) { v->fade += (m60 ? LFO_RAMP_60 : LFO_RAMP)[dl]; if (v->fade > 32767) v->fade = 32767; }
        ++v->blocks;
        lfo = (lfo * v->fade) >> 15;
    }
    // ---- pitch: the range (16' 8' 4'), the LFO's vibrato
    u32 st = step;
    const int range = p[P_OSC_RANGE];
    if (range == 0) st >>= 1;
    else if (range == 2) st = st >= 0x80000000u ? 0xffffffffu : st << 1;
    const int vib = (PITCH_DEPTH[clampi(p[P_OSC_LFO_MOD], 0, 255)] * lfo) >> 15;
    if (vib) st = exp2_step(st, vib);
    const Blep b = blep_for(st);
    // ---- the cutoff in Q8 octaves above 8 Hz at the block's end: the slider, key follow (pivot C4, the note as played,
    // before the range), the envelope (signed: ENV MOD with its polarity), the LFO
    const int note8 = log2_q8(step) - 6020;
    int oct = (m60 ? CUT_OCT_60 : CUT_OCT)[clampi(p[P_CUTOFF], 0, 255)];
    oct += (clampi(p[P_FLT_KEY_FOLLOW], 0, 255) * note8) >> 8;
    if (m60) {                                            // the 60's measured depths (a dead zone, a slow start)
        const int em = clampi(p[P_ENV_MOD], -255, 255);
        const int ed = em < 0 ? -(int)ENVD_60[-em] : (int)ENVD_60[em];
        oct += (ed * (e1 >> 15)) >> 15;
        oct += ((int)FLFO_60[clampi(p[P_FLT_LFO_MOD], 0, 255)] * lfo) >> 15;
    } else {
        oct += (((clampi(p[P_ENV_MOD], -255, 255) * 3428) >> 8) * (e1 >> 15)) >> 15;   // 0.105 octave a CC
        oct += (((clampi(p[P_FLT_LFO_MOD], 0, 255) * 894) >> 8) * lfo) >> 15;          // 0.0274 octave a CC
    }
    oct = clampi(oct, 0, OCT_MOST_Q8);
    const int G1 = coefficient(oct);
    // the resonance, eased above 1 kHz (measured), and its feedback's divisor 1 / (1 + k G^4), Q15
    int k = (m60 ? RES_K_60 : RES_K)[clampi(p[P_RESONANCE], 0, 255)];               // Q12
    if (oct > OCT_1K && k < 16384) k = (k * clampi(4096 - (((oct - OCT_1K) * 246) >> 8), 2867, 4096)) >> 12;   // not at the top (it self-oscillates everywhere)
    const int G4 = (((G1 * G1) >> 15) * ((G1 * G1) >> 15)) >> 15;
    const int d1 = (int)udiv(1u << 30, (u32)(32768 + ((k * G4) >> 12)));          // Q15
    const int comp = 4096 + ((k * 1475) >> 12);                                    // the input gain 1 + 0.36 k, Q12
    // G ramps through the block; G^4 and the divisor are the block end's (they move slowly): the feedback is
    // fb = (S A + x B) >> 12 with A = k d and B = k G^4 d, so a frame needs no division and few products
    const int g0 = v->g < 0 ? G1 << 16 : v->g;
    const int dg = ((G1 << 16) - g0) >> 6;                                          // over 64 frames
    v->g = G1 << 16; v->d = d1;
    const int A = (k * d1) >> 15, B = (k * ((G4 * d1) >> 15)) >> 15;                 // Q12
    // ---- the DCO's settings
    const int saw_on = p[P_SAW_SW] != 0, sqr_on = p[P_SQR_SW] != 0;
    const int sub = p[P_SUB_SW] ? (m60 ? SUB_60 : SUB)[clampi(p[P_SUB_LEVEL], 0, 255)] : 0;   // Q14
    int wsaw, wsqr;                                       // Q14
    if (m60) {                                            // the 60 (measured): a sum, the pulse the other way up; 0.85 alone
        if (saw_on && sqr_on) { wsaw = 16548; wsqr = -13763; }
        else { wsaw = saw_on ? 16384 : 0; wsqr = sqr_on ? 13926 : 0; }
    } else {
        if (saw_on && sqr_on) { wsaw = 6554; wsqr = 19661; }        // the 106: 0.40 saw, 1.20 square
        else { wsaw = saw_on ? 16384 : 0; wsqr = sqr_on ? 12616 : 0; }   // alone: 1, 0.77
        if (sub && wsaw) wsaw = (int)udiv((u32)wsaw * 17203u, (u32)(17203 + sub));   // the saw halves under a full sub (1.05)
    }
    const int noise = (m60 ? NOISE_60 : NOISE)[clampi(p[P_NOISE_LEVEL], 0, 255)];   // Q14
    // the pulse's width: MAN, or swept to 50 % by the LFO or the envelope
    u32 duty = m60 ? DUTY_60[clampi(p[P_PWM], 0, 255)] : 2104533975u + (u32)clampi(p[P_PWM], 0, 255) * 7916172u;   // 0.49 .. 0.96 of a cycle
    const int src = p[P_PWM_SOURCE];
    if (src == 1) duty = 0x80000000u + (u32)(((int)((duty - 0x80000000u) >> 16) * ((lfo >> 1) + 16384)) >> 15 << 16);
    else if (src == 2) duty = 0x80000000u + (u32)(((int)((duty - 0x80000000u) >> 16) * (e1 >> 15)) >> 15 << 16);
    const u32 off = 0u - duty;                            // the second saw's distance: high for ph < duty
    const u32 sub_at = m60 ? 0x80000000u : 0u;           // where the sub flips: the saw's reset (106), or its middle (60, 90 degrees)
    // ---- the output section
    const int vca = (m60 ? VCA_60 : VCA)[clampi(p[P_AMP_LEVEL], 0, 255)];       // Q15
    const int shelf = (m60 ? SHELF_60 : SHELF)[clampi(p[P_HPF], 0, 255)];       // Q12, the shelf's gain less one
    const int hg = (m60 ? HP_G_60 : HP_G)[clampi(p[P_HPF], 0, 255)];            // Q15, 0 none
    // the VCA and the level as one gain ramped through the block, Q15
    int av0 = mulq15(a0, vca), av1 = mulq15(a1, vca);   // Q30
    if (m60) { av0 += av0 >> 2; av1 += av1 >> 2; }       // the 60's level against the 106's (+1.9 dB, fitted to its recordings)
    // the input gain folded into the mix
    const int wsaw_c = (wsaw * comp) >> 12, wsqr_c = (wsqr * comp) >> 12, sub_c = (sub * comp) >> 12, noise_c = (noise * comp) >> 12;
    VoiceIo io = {v->ph, v->flip, v->rng};
    // pass 1: the DCO and the noise into out (Q12, the input gain in it)
    if (wsqr_c) dco<1>(&io, st, b, off, wsaw_c, wsqr_c, out); else dco<0>(&io, st, b, off, wsaw_c, wsqr_c, out);
    // a note's start kicks the filter (the hardware's own noise starts a self-oscillating filter; ours has none)
    if (events & (u32)BEGINS) out[0] += 1024;
    // pass 1b: to 44,100; then the sub and the noise there (half the work); pass 2: the low-pass; pass 3: the VCA,
    // the HPF section, the output held back to 88,200
    decimate(v, out, half);
    // junop1 7: on the 60, at the top of the resonance (PRM 226 and up, where the filter self-oscillates), a note starts
    // the ring with a strong kick at the filter's input, as the JU-06A's free-running oscillation is there from the
    // start; 1,024 at 88,200 decayed in the integer stages at low cutoffs before it could grow (Synth Drum silent)
    if (m60 && (events & (u32)BEGINS) && p[P_RESONANCE] >= 226) half[0] += 8192;
    if (sub_c) {                                          // the sub's step at 44,100: two of the DCO's
        const u32 st2 = st >= 0x80000000u ? 0xffffffffu : st << 1;
        sub_pass(&io, st2, blep_for(st2), sub_at, sub_c, half);
    }
    io.ph += st * (u32)FRAMES;
    if (noise_c) {
        u32 rng = io.rng;
        for (u32 n = 0; n < (u32)HALF; ++n) { rng = next(rng); half[n] += ((((int)(rng >> 16) - 32768) >> 3) * noise_c) >> 14; }
        io.rng = rng;
    }
    v->ph = io.ph; v->flip = io.flip; v->rng = io.rng;
    filter(v, half, g0, dg, A, B);
    v->level = output(v, half, out, av0, (av1 - av0) >> 6, shelf, hg, m60);
}


}  // namespace junop1
#endif
