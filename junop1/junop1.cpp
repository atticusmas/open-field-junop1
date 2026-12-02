// junop1: a Juno synth engine for the OP-1 Field, fitted to measurements of a Roland JU-06A (its JUNO-106 side and its
// JUNO-60 side), an open-field pack of level 10 (a synth engine of level 9, values kept with the sound
// at level 7, its page reading values as heard). It names no address of the unit's and changes no place of the
// firmware. No chorus: the Juno chorus is JUNEAUX on T3 (wagons).
//
// What one meets on the unit: `junop1` in the unit's engine list (shift and T1 on a synth sound), a folder `junop1` of its
// sounds in the sound list, and on T1 a Juno slider bank (tools/junop1_face.py) in five sections, T1 again stepping
// through them: MAIN, DCO, VCF, ENV, LFO. Each knob has a column of two faders, its own value and the one with shift.
//   MAIN  pwm, env (signed: left of the middle the inverted envelope), cut, res; shift: sub, hpf, rate, patch
//         (the unit's own knob values: the LFOs move them, TE saves them). PATCH picks one of the 128 JU-06A patches
//         (60 side 1-1 .. 8-8, then 106 side) and sets every value from it.
//   DCO   range (16' 8' 4'), lfo (pitch), pwm, pwm mode (man, lfo, env); shift: saw, sqr, sub, noise
//   VCF   hpf, env, lfo, kybd; shift: cut, res
//   ENV   a, d, s, r; shift: vca (env or gate), level
//   LFO   rate, delay, wave, trig; shift: model (106 or 60)
// On DCO .. LFO the page takes the four knobs; a knob's click returns to MAIN. Values that are not the unit's knob
// values are kept in the sound's member `junop1` (a list), written when the unit saves the sound.
// The engine's own Juno ADSR drives filter and VCA; its sounds set T2 to a plain gate (attack at once, sustain full,
// release long). The unit's play mode (poly, mono, legato, unison), glide and bend work as on any engine.
#include "build_r6e_card.h"
#include "junop1_dsp.h"

typedef unsigned int u32;
using namespace junop1;

static_assert((int)OP1F_VOICE_BEGINS == (int)BEGINS && (int)OP1F_VOICE_ENDS == (int)ENDS && (int)OP1F_VOICE_FRESH == (int)FRESH,
              "the voice's events are the base's");

extern "C" const Op1fCard op1f_card_junop1 OP1F_NAMED("op1f_card_junop1");

enum { ASK = 0, FRAME_LEVEL_4 = 40, BLOCK_LEVEL_9 = 52, INPUT_LEVEL_4 = 40, SLOTS = 8, Q = 1024 };
// The eight values of the engine ask (recipe.json), the knob words.
enum { V_PWM, V_ENV, V_CUT, V_RES, V_SUB, V_HPF, V_RATE, V_PATCH, VALUES };
enum { MODEL = P_COUNT, EXTRA = P_COUNT + 1 };            // the member's list: the 36 values and the model
static const int DEFAULT_PATCH = 68;                     // 106 1-5 moving strings: a sound picked fresh

// ---------------------------------------------------------------- the sound's values, for the audio thread
// Each slot's 37 values as single words, written by the frame function, read by the render (the knob values come
// in the block itself).
static volatile int slot_p[SLOTS][EXTRA];
static volatile int slot_ready[SLOTS];
static Voice voices[VOICES];
static Lfo lfo = {0, 0, 0x1234567u};
static u32 last_voice = 99;
static volatile u32 renders[VOICES];

extern "C" void junop1_render(const Op1fVoiceBlock* now) OP1F_NAMED("junop1_render");
extern "C" void junop1_render(const Op1fVoiceBlock* now) {
    int* out = now->out;
    if (now->bytes < (u32)BLOCK_LEVEL_9 || now->frames != (u32)FRAMES || now->voice >= (u32)VOICES || now->slot >= (u32)SLOTS) {
        for (u32 k = 0; k < (u32)FRAMES; ++k) out[k] = 0;
        return;
    }
    const u32 s = now->slot;
    int p[P_COUNT];
    const int src = slot_ready[s] ? (int)s : -1;
    for (int i = 0; i < P_COUNT; ++i) p[i] = src >= 0 ? slot_p[s][i] : PATCH[DEFAULT_PATCH][i];
    const int* v = now->values;
    p[P_PWM] = v[V_PWM];
    p[P_ENV_MOD] = v[V_ENV];                                // signed: the polarity folded in
    p[P_CUTOFF] = v[V_CUT];
    p[P_RESONANCE] = v[V_RES];
    p[P_SUB_LEVEL] = v[V_SUB]; p[P_SUB_SW] = v[V_SUB] > 0;
    p[P_HPF] = v[V_HPF];
    p[P_LFO_RATE] = v[V_RATE];
    const int model = src >= 0 ? slot_p[s][MODEL] : M106;
    if (now->voice <= last_voice) lfo_tick(&lfo, p);        // a new block: the voices come in order, 0 .. 5
    last_voice = now->voice;
    render(&voices[now->voice], now->voice, p, model, &lfo, now->step, now->events, out);
    renders[now->voice] = renders[now->voice] + 1u;
}

// ---------------------------------------------------------------- what the page shows and turns
enum { K_KNOB, K_EXTRA, K_NONE };
enum { L_NUM, L_RANGE, L_PWMSRC, L_ONOFF, L_WAVE, L_TRIG, L_VCA, L_MODEL, L_SIGNED, L_PATCH };
struct Entry { unsigned char kind, index, look, steps; const char* name; const char* word; };
// Five sections x eight entries (the four knobs, then with shift). index: a value (K_KNOB) or a member's place (K_EXTRA).
static const Entry SECTION[5][8] = {
    {{K_KNOB, V_PWM, L_NUM, 0, "pwm", "pwm"}, {K_KNOB, V_ENV, L_SIGNED, 0, "env", "env"}, {K_KNOB, V_CUT, L_NUM, 0, "cut", "cutoff"},
     {K_KNOB, V_RES, L_NUM, 0, "res", "res"}, {K_KNOB, V_SUB, L_NUM, 0, "sub", "sub"}, {K_KNOB, V_HPF, L_NUM, 0, "hpf", "hpf"},
     {K_KNOB, V_RATE, L_NUM, 0, "rate", "lfo rate"}, {K_KNOB, V_PATCH, L_PATCH, 0, "patch", "patch"}},
    {{K_EXTRA, P_OSC_RANGE, L_RANGE, 3, "range", "range"}, {K_EXTRA, P_OSC_LFO_MOD, L_NUM, 0, "lfo", "dco lfo"},
     {K_KNOB, V_PWM, L_NUM, 0, "pwm", "pwm"}, {K_EXTRA, P_PWM_SOURCE, L_PWMSRC, 3, "mode", "pwm mode"},
     {K_EXTRA, P_SAW_SW, L_ONOFF, 2, "saw", "saw"}, {K_EXTRA, P_SQR_SW, L_ONOFF, 2, "sqr", "square"},
     {K_KNOB, V_SUB, L_NUM, 0, "sub", "sub"}, {K_EXTRA, P_NOISE_LEVEL, L_NUM, 0, "noise", "noise"}},
    {{K_KNOB, V_HPF, L_NUM, 0, "hpf", "hpf"}, {K_KNOB, V_ENV, L_SIGNED, 0, "env", "env"},
     {K_EXTRA, P_FLT_LFO_MOD, L_NUM, 0, "lfo", "vcf lfo"}, {K_EXTRA, P_FLT_KEY_FOLLOW, L_NUM, 0, "kybd", "kybd"},
     {K_KNOB, V_CUT, L_NUM, 0, "cut", "cutoff"}, {K_KNOB, V_RES, L_NUM, 0, "res", "res"}, {K_NONE, 0, 0, 0, "", ""}, {K_NONE, 0, 0, 0, "", ""}},
    {{K_EXTRA, P_ATTACK, L_NUM, 0, "a", "attack"}, {K_EXTRA, P_DECAY, L_NUM, 0, "d", "decay"},
     {K_EXTRA, P_SUSTAIN, L_NUM, 0, "s", "sustain"}, {K_EXTRA, P_RELEASE, L_NUM, 0, "r", "release"},
     {K_EXTRA, P_AMP_MODE, L_VCA, 2, "vca", "vca"}, {K_EXTRA, P_AMP_LEVEL, L_NUM, 0, "level", "level"}, {K_NONE, 0, 0, 0, "", ""}, {K_NONE, 0, 0, 0, "", ""}},
    {{K_KNOB, V_RATE, L_NUM, 0, "rate", "lfo rate"}, {K_EXTRA, P_LFO_DELAY_TIME, L_NUM, 0, "delay", "lfo delay"},
     {K_EXTRA, P_LFO_WAVE, L_WAVE, 7, "wave", "lfo wave"}, {K_EXTRA, P_LFO_TRIG, L_TRIG, 2, "trig", "lfo trig"},
     {K_EXTRA, MODEL, L_MODEL, 2, "model", "model"}, {K_NONE, 0, 0, 0, "", ""}, {K_NONE, 0, 0, 0, "", ""}, {K_NONE, 0, 0, 0, "", ""}},
};
static const char* const SECTION_NAME[5] = {"main", "dco", "vcf", "env", "lfo"};
static const char* const RANGE_W[3] = {"16'", "8'", "4'"};
static const char* const PWMSRC_W[3] = {"man", "lfo", "env"};
static const char* const WAVE_W[7] = {"tri", "sqr", "saw", "ramp", "sine", "rand", "rand2"};

// ---------------------------------------------------------------- shared words of the input and frame functions
static volatile u32 shown_where, shown_how;
static volatile int section;                              // 0 MAIN .. 4 LFO (the input writes, the frame reads)
static volatile int turned[2][4];                         // turns the input took on DCO .. LFO (1024 a detent): only the input adds
static volatile int patch_turned;                         // shift + red on MAIN: PATCH a patch a detent (the input adds)
static int patch_used;
static int used[2][4];                                    // what the frame has applied of them
static volatile u32 kept_note[SLOTS];                     // the base's notices (changed): only it writes
static volatile u32 kept_how[SLOTS];
static u32 kept_seen[SLOTS];

extern "C" void junop1_shown(unsigned where, unsigned how) OP1F_NAMED("junop1_shown");
extern "C" void junop1_shown(unsigned where, unsigned how) { shown_where = where; shown_how = how; }

extern "C" void junop1_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("junop1_changed");
extern "C" void junop1_changed(unsigned where, unsigned which, unsigned how) {
    if (where != (unsigned)OP1F_KEEP_SYNTH || which >= (unsigned)SLOTS) return;
    if (how == (unsigned)OP1F_KEPT_SAVED) return;
    kept_how[which] = how;
    kept_note[which] = kept_note[which] + 1u;
}

extern "C" int junop1_input(const Op1fInput* e) OP1F_NAMED("junop1_input");
extern "C" int junop1_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_4 || !e->mine) return 0;
    if (e->what == (u32)OP1F_DOWN && e->key == 6u) { section = section >= 4 ? 0 : section + 1; return 1; }   // T1: the next section
    if (e->what == (u32)OP1F_UP && e->key == 6u) return 1;
    if (section == 0) {                                                          // MAIN: the knobs are the unit's but PATCH,
        if (e->what == (u32)OP1F_TURN && e->key == 3u && e->shift) { patch_turned += e->turn; return 1; }   // one patch a detent
        return 0;
    }
    if (e->what == (u32)OP1F_TURN && e->key < 4u) { turned[e->shift ? 1 : 0][e->key] += e->turn; return 1; }
    if ((e->what == (u32)OP1F_DOWN || e->what == (u32)OP1F_DOWN_SHIFT) && e->key >= 54u && e->key <= 57u) { section = 0; return 1; }
    if (e->what == (u32)OP1F_UP && e->key >= 54u && e->key <= 57u) return 1;
    return 0;
}

// ---------------------------------------------------------------- the member: the 37 values as a list
static u32 put_int(char* o, u32 at, int v) {
    if (v < 0) { o[at++] = '-'; v = -v; }
    char b[8]; int n = 0;
    do { int q = (v * 52429) >> 19; b[n++] = (char)('0' + (v - 10 * q)); v = q; } while (v && n < 7);   // v < 81920
    while (n) o[at++] = b[--n];
    return at;
}
static void member_text(const int* x, char* o) {
    u32 at = 0;
    o[at++] = '[';
    for (int i = 0; i < EXTRA; ++i) { at = put_int(o, at, x[i]); o[at++] = i < EXTRA - 1 ? ',' : ']'; }
    o[at] = 0;
}
static int member_parse(const char* t, int* x) {          // 1 when all 37 numbers were there
    while (*t == ' ') ++t;
    if (*t != '[') return 0;
    ++t;
    for (int i = 0; i < EXTRA; ++i) {
        while (*t == ' ' || *t == ',') ++t;
        int neg = 0; if (*t == '-') { neg = 1; ++t; }
        int v = 0, any = 0;
        while (*t >= '0' && *t <= '9') { if (v < 100000) v = v * 10 + (*t - '0'); ++t; any = 1; }
        if (!any) return 0;
        x[i] = neg ? -v : v;
    }
    return 1;
}

static int ex[SLOTS][EXTRA];                              // the frame's own copy
static int patch_seen[SLOTS];
static u32 slot_known;                                    // bit per slot: its values have been read

static void publish(u32 s) {
    for (int i = 0; i < EXTRA; ++i) slot_p[s][i] = ex[s][i];
    slot_ready[s] = 1;
}
static void from_patch(u32 s, int pat) {
    for (int i = 0; i < P_COUNT; ++i) ex[s][i] = PATCH[pat][i];
    ex[s][MODEL] = pat < 64 ? M60 : M106;
}
static void save_member(u32 s) {
    char t[256];
    member_text(ex[s], t);
    op1f_value_set(&op1f_card_junop1, OP1F_KEEP_SYNTH, s, "junop1", t);
}
static void set_knob(u32 s, int index, int value) { op1f_param_set(&op1f_card_junop1, ASK, s, (unsigned)index, value); }
// A patch taken whole: its values into the member and its eight knob values set.
static void take_patch(u32 s, int pat) {
    from_patch(s, pat);
    const unsigned char* q = PATCH[pat];
    set_knob(s, V_PWM, q[P_PWM]);
    set_knob(s, V_ENV, q[P_ENV_POLARITY] ? q[P_ENV_MOD] : -(int)q[P_ENV_MOD]);
    set_knob(s, V_CUT, q[P_CUTOFF]);
    set_knob(s, V_RES, q[P_RESONANCE]);
    set_knob(s, V_SUB, q[P_SUB_SW] ? q[P_SUB_LEVEL] : 0);
    set_knob(s, V_HPF, q[P_HPF]);
    set_knob(s, V_RATE, q[P_LFO_RATE]);
    set_knob(s, V_PATCH, pat);
    patch_seen[s] = pat;
    save_member(s);
    publish(s);
}
// The slot's values read again (a start, a sound loaded, the engine picked): the member, or the patch's.
static void read_slot(u32 s, int fresh_pick) {
    char t[300];
    int pat = DEFAULT_PATCH;
    op1f_param_get(&op1f_card_junop1, ASK, s, V_PATCH, &pat);
    pat = clampi(pat, 0, 127);
    int n = op1f_value_get(&op1f_card_junop1, OP1F_KEEP_SYNTH, s, "junop1", t, sizeof t);
    if (n > 0 && member_parse(t, ex[s])) {
        ex[s][MODEL] = ex[s][MODEL] ? M60 : M106;
        patch_seen[s] = pat;
        publish(s);
    } else if (fresh_pick) {
        take_patch(s, DEFAULT_PATCH);                     // picked on a sound of another engine: start from a Juno patch
    } else {
        from_patch(s, pat);                               // one of junop1's own sounds: the patch it names
        patch_seen[s] = pat;
        publish(s);
    }
    slot_known |= 1u << s;
}

// ---------------------------------------------------------------- the page
static struct Page {
    void* doc; u32 stood, made;
    void *cap[8], *dot[5], *row[2], *vd[6], *vl[6];
    int capv[8], sec, shift, vstate[6], patch, read_until, read_on, first;
    int shown_val[8];
    u32 vrend[6];
} pg;

static void show(void* g, int on) { if (g) op1f_show(g, on); }
static void move_y(void* g, int dy) { if (!g) return; int m[9] = {Q, 0, 0, 0, Q, 0, 0, dy, Q}; op1f_move(g, m); }
static u32 put_text(char* o, u32 at, const char* t) { while (*t) o[at++] = *t++; return at; }

static void make_page() {
    Page& p = pg;
    p.doc = op1f_picture(&op1f_card_junop1, "junop1.svg");
    if (!p.doc) return;
    char n[12] = {'j', 't', '_', 'c', 'a', 'p', '0', 0};
    for (int i = 0; i < 8; ++i) { n[6] = (char)('0' + i); p.cap[i] = op1f_node(p.doc, n); p.capv[i] = -1; p.shown_val[i] = -99999; }
    char d[10] = {'j', 't', '_', 'd', 'o', 't', '0', 0};
    for (int i = 0; i < 5; ++i) { d[6] = (char)('0' + i); p.dot[i] = op1f_node(p.doc, d); }
    p.row[0] = op1f_node(p.doc, "jt_row0"); p.row[1] = op1f_node(p.doc, "jt_row1");
    char v[8] = {'j', 't', '_', 'v', '0', 'd', 0};
    for (int i = 0; i < 6; ++i) { v[4] = (char)('0' + i); v[5] = 'd'; p.vd[i] = op1f_node(p.doc, v); v[5] = 'l'; p.vl[i] = op1f_node(p.doc, v); p.vstate[i] = -1; }
    p.sec = -1; p.shift = -1; p.patch = -1; p.first = 1;
    op1f_text(p.doc, "jt_title", "junop1", 0);
    op1f_text(p.doc, "jt_read", "", 270);
}

// An entry's value and its range for the fader (lo .. hi) and the words for it.
static int entry_value(u32 s, const Entry& e, int* lo, int* hi) {
    *lo = 0; *hi = 255;
    if (e.kind == K_KNOB) {
        int x = 0;
        if (op1f_param_heard(&op1f_card_junop1, ASK, s, e.index, &x) != 0) op1f_param_get(&op1f_card_junop1, ASK, s, e.index, &x);
        if (e.index == V_ENV) *lo = -255;
        if (e.index == V_PATCH) *hi = 127;
        return x;
    }
    if (e.kind == K_EXTRA) { if (e.steps) *hi = e.steps - 1; return ex[s][e.index]; }
    return 0;
}
static u32 words(char* t, u32 at, const Entry& e, int x) {
    switch (e.look) {
    case L_RANGE: return put_text(t, at, RANGE_W[clampi(x, 0, 2)]);
    case L_PWMSRC: return put_text(t, at, PWMSRC_W[clampi(x, 0, 2)]);
    case L_ONOFF: return put_text(t, at, x ? "on" : "off");
    case L_WAVE: return put_text(t, at, WAVE_W[clampi(x, 0, 6)]);
    case L_TRIG: return put_text(t, at, x ? "key" : "free");
    case L_VCA: return put_text(t, at, x ? "env" : "gate");
    case L_MODEL: return put_text(t, at, x ? "60" : "106");
    default: return put_int(t, at, x);
    }
}
// The patch's name as the head shows it: "106 1-5 moving strings".
static void patch_words(char* t, int pat) {
    u32 at = put_text(t, 0, pat < 64 ? "60 " : "106 ");
    int i = pat & 63;
    t[at++] = (char)('1' + (i >> 3)); t[at++] = '-'; t[at++] = (char)('1' + (i & 7)); t[at++] = ' ';
    at = put_text(t, at, PATCH_NAME[pat]);
    t[at] = 0;
}

static void dress(u32 s, const Op1fFrame* now) {
    Page& p = pg;
    void* d = p.doc;
    const int sec = section, sh = now->shift ? 1 : 0;
    if (sec != p.sec) {
        for (int i = 0; i < 5; ++i) show(p.dot[i], i == sec);
        op1f_text_set(d, "jt_sec", SECTION_NAME[sec], 0, OP1F_RIGHT);
        for (int i = 0; i < 8; ++i) { show(p.cap[i], SECTION[sec][i].kind != K_NONE); p.capv[i] = -1; p.shown_val[i] = -99999; }
        p.shift = -1;
    }
    if (sh != p.shift || sec != p.sec) {
        show(p.row[0], !sh); show(p.row[1], sh);
        for (int k = 0; k < 4; ++k) {
            char n[8] = {'j', 't', '_', 'l', 'a', 'b', (char)('0' + k), 0};
            const Entry& e = SECTION[sec][sh * 4 + k];
            if (e.look == L_RANGE || e.look == L_PWMSRC || e.look == L_WAVE || e.look == L_VCA || e.look == L_MODEL || e.look == L_TRIG) {
                p.shown_val[sh * 4 + k] = -99999;          // a switch: its label is its state, set below
            } else {
                op1f_text_set(d, n, e.name, 110, OP1F_CENTRE);
            }
        }
        p.shift = sh; p.sec = sec;
    }
    int changed = -1, changed_v = 0;
    for (int i = 0; i < 8; ++i) {
        const Entry& e = SECTION[sec][i];
        if (e.kind == K_NONE) continue;
        int lo, hi, x = entry_value(s, e, &lo, &hi);
        // the cap's height: (x - lo) / (hi - lo) of the 90 px travel, by multiplication with a reciprocal per range
        int span = hi - lo, h;
        if (span == 255) h = ((x - lo) * 361) >> 10;       // 90 / 255
        else if (span == 510) h = ((x - lo) * 181) >> 10;  // 90 / 510
        else if (span == 127) h = ((x - lo) * 726) >> 10;  // 90 / 127
        else if (span == 6) h = (x - lo) * 15;
        else if (span == 2) h = (x - lo) * 45;
        else h = (x - lo) * 90;                            // span 1
        h = clampi(h, 0, 90);
        if (h != p.capv[i]) { move_y(p.cap[i], -h * Q); p.capv[i] = h; }
        if (x != p.shown_val[i]) {
            if (p.shown_val[i] != -99999 && !p.first) { changed = i; changed_v = x; }
            p.shown_val[i] = x;
            if ((i >> 2) == sh && (e.look == L_RANGE || e.look == L_PWMSRC || e.look == L_WAVE || e.look == L_VCA || e.look == L_MODEL || e.look == L_TRIG)) {
                char n[8] = {'j', 't', '_', 'l', 'a', 'b', (char)('0' + (i & 3)), 0}, t[12];
                t[words(t, 0, e, x)] = 0;
                op1f_text_set(d, n, t, 110, OP1F_CENTRE);
            }
        }
    }
    // the readout: the value just turned, for a moment
    if (changed >= 0) {
        const Entry& e = SECTION[sec][changed];
        char t[28];
        u32 at = put_text(t, 0, e.word); t[at++] = ' ';
        at = words(t, at, e, changed_v); t[at] = 0;
        op1f_text(d, "jt_read", t, 270);
        p.read_until = (int)now->ms + 1500; p.read_on = 1;
    } else if (shown_how & (u32)OP1F_SHOWN_OFF) {
        op1f_text(d, "jt_read", "switched off", 270); p.read_on = 1; p.read_until = (int)now->ms;
    } else if (p.read_on && (int)now->ms - p.read_until >= 0) {
        op1f_text(d, "jt_read", "", 270); p.read_on = 0;
    }
    int pat = 0;
    op1f_param_get(&op1f_card_junop1, ASK, s, V_PATCH, &pat);
    if (pat != p.patch) { char t[32]; patch_words(t, clampi(pat, 0, 127)); op1f_text(d, "jt_patch", t, 340); p.patch = pat; }
    // the six voices: lit while one sounds out (rendered since the last frame and loud enough)
    for (int i = 0; i < 6; ++i) {
        const u32 r = renders[i];
        int st = r != p.vrend[i] && voices[i].level > 40 ? 1 : 0;
        p.vrend[i] = r;
        if (st != p.vstate[i]) { show(p.vd[i], !st); show(p.vl[i], st); p.vstate[i] = st; }
    }
    p.first = 0;
}

// The turns the input took on DCO .. LFO applied to the shown sound's values.
static void apply_turns(u32 s) {
    const int sec = pg.sec;
    {   // PATCH by detents (the unit's own knob steps two patches a detent over 128)
        const int got = patch_turned;
        int delta = got - patch_used;
        int det = delta >= 0 ? delta >> 10 : -((-delta) >> 10);
        if (det) {
            patch_used += det * 1024;
            int pat = patch_seen[s];
            op1f_param_get(&op1f_card_junop1, ASK, s, V_PATCH, &pat);
            take_patch(s, clampi(pat + det, 0, 127));
        }
    }
    for (int r = 0; r < 2; ++r) for (int k = 0; k < 4; ++k) {
        const int got = turned[r][k];
        int delta = got - used[r][k];
        if (!delta) continue;
        if (sec <= 0) { used[r][k] = got; continue; }
        const Entry& e = SECTION[sec][r * 4 + k];
        int det = delta >= 0 ? delta >> 10 : -((-delta) >> 10);   // whole detents
        if (!det) continue;
        used[r][k] += det * 1024;
        if (e.kind == K_NONE) continue;
        int lo, hi, x = entry_value(s, e, &lo, &hi);
        const int stepv = e.steps ? 1 : 2;                       // a continuous value: two of 255 a detent
        x = clampi(x + det * stepv, lo, hi);
        if (e.kind == K_KNOB) set_knob(s, e.index, x);
        else { ex[s][e.index] = x; publish(s); save_member(s); }
    }
}

extern "C" void junop1_frame(const Op1fFrame* now) OP1F_NAMED("junop1_frame");
extern "C" void junop1_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    // the slots that play junop1: their values read at a notice, PATCH followed when it is turned
    const u32 riding = op1f_riding(&op1f_card_junop1, ASK);
    for (u32 s = 0; s < (u32)SLOTS; ++s) {
        if (!(riding & (1u << s))) { if (kept_seen[s] != kept_note[s]) kept_seen[s] = kept_note[s]; continue; }
        const u32 note = kept_note[s];
        if (note != kept_seen[s] || !(slot_known & (1u << s))) {
            // picked on a sound of another engine (the engine changed and the sound holds no member of ours): the
            // default patch, taken whole; otherwise the member, or the patch the sound names
            read_slot(s, note != kept_seen[s] && kept_how[s] == (u32)OP1F_KEPT_ENGINE);
            kept_seen[s] = note;
            continue;
        }
        int pat = patch_seen[s];
        op1f_param_get(&op1f_card_junop1, ASK, s, V_PATCH, &pat);
        if (pat != patch_seen[s]) take_patch(s, clampi(pat, 0, 127));
    }
    if (!pg.made) {
        if (!(shown_how & (u32)OP1F_SHOWN_UP)) return;
        pg.made = 1;
        make_page();
        op1f_log(3, "../src/main/junop1.cpp", 1, "junop1: its page made");
    }
    if (!pg.stood) {
        if (op1f_page_stand_in(&op1f_card_junop1, ASK, pg.doc)) pg.stood = 1;
    }
    const u32 how = shown_how, where = shown_where;
    if (now->page == &op1f_card_junop1 && pg.doc && (how & (u32)OP1F_SHOWN_UP) && where < (u32)SLOTS) {
        apply_turns(where);
        dress(where, now);
    }
}
