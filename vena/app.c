/* SPDX-License-Identifier: MPL-2.0 */
/* VENA 1.0 for the M-VAVE FM-1: a pocket venous mechanism in the look of
 * ANAL AUDIO. 2-op FM, 32 presets in six categories, four projects, a
 * 16-step sequencer, an arpeggiator, FX, a Winamp-flavoured home screen
 * and the ANAL TOOL joke page. */
#include "fastmath.h"

void app_say(const char *a, const char *b);
#define SET_MAGIC 0x56454E41u            /* "VENA" */
#define SET_VER 3u
#define NSTEP 16                          /* sequencer steps per pattern */
#define NPAT 16                           /* patterns */

/* sequencer step: 0 empty; note 1..108; bit8 accent; bit9 slide */
#define STEP_ACCENT 0x100u
#define STEP_SLIDE  0x200u
#define STEP_NOTE   0xFFu

typedef struct {
    uint32_t magic;
    int8_t octave;                       /* -2 .. +2 */
    uint8_t pre;                         /* preset 0 .. NPRE-1 */
    uint8_t ratio_i;                     /* RATIO table */
    uint8_t idx;                         /* FM index, 0 .. 127 */
    uint8_t grit;                        /* drive, 0 .. 127 */
    uint8_t sus;                         /* decay, 0 .. 127 */
    uint8_t page;                        /* PG_* */
    uint8_t ble_off;
    uint8_t ver;
    /* ---- v2: the rest of the synthesiser ---- */
    uint8_t attack;                      /* 0 .. 127 */
    uint8_t release;                     /* 0 .. 127 */
    uint8_t sustain;                     /* 0 .. 127 */
    uint8_t cutoff;                      /* 0 .. 127 */
    uint8_t reso;                        /* 0 .. 127 */
    uint8_t filt;                        /* FILT_* */
    uint8_t sub;                         /* sub level, 0 .. 127 */
    uint8_t tok;                         /* "TOK" transient level, 0 .. 127 */
    uint8_t lfo_rate;                    /* 0 .. 127 */
    uint8_t lfo_depth;                   /* 0 .. 127 */
    uint8_t lfo_dest;                    /* LFO_DEST_* */
    uint8_t drive_type;                  /* DRIVE_* */
    uint8_t chorus;                      /* 0 .. 127 */
    uint8_t delay_amt;                   /* 0 .. 127 */
    uint8_t reverb_amt;                  /* 0 .. 127 */
    uint8_t glide;                       /* 0 .. 127 */
    uint8_t osc2_ratio;                  /* RATIO table */
    uint8_t osc2_level;                  /* 0 .. 127 */
    uint8_t wave1;                       /* WAVE_* */
    uint8_t wave2;                       /* WAVE_* */
    /* ---- transport & patterns ---- */
    uint8_t tempo;                       /* BPM 40 .. 240, stored -40 */
    uint8_t seq_len;                     /* 1 .. NSTEP */
    uint8_t seq_rate;                    /* 1,2,4: steps per sixteenth=1..? */
    uint8_t seq_gate;                    /* 0 .. 127 */
    uint8_t arp;                         /* 0 off, ARP_* */
    uint8_t arp_rate;                    /* 0 .. 127 */
    uint8_t arp_oct;                     /* 0 .. 2 */
    uint8_t pat;                         /* current pattern */
    uint8_t proj;                        /* the VENA project 0 .. NPROJ-1 */
    uint16_t steps[NPAT][NSTEP];         /* patterns */
} settings_t;
static settings_t set;
static uint8_t set_dirty;

#define FILT_OFF 0
#define FILT_LP 1
#define FILT_HP 2
#define FILT_BP 3
#define NFILT 4
#define DRIVE_SOFT 0
#define DRIVE_HARD 1
#define DRIVE_FUZZ 2
#define DRIVE_FOLD 3
#define NDRIVE 4
#define WAVE_SIN 0
#define WAVE_TRI 1
#define WAVE_SAW 2
#define WAVE_SQR 3
#define NWAVE 4
#define LFO_DEST_PITCH 0
#define LFO_DEST_INDEX 1
#define LFO_DEST_CUTOFF 2
#define LFO_DEST_GRIT 3
#define NLFODEST 4
#define ARP_UP 1
#define ARP_DOWN 2
#define ARP_UPDOWN 3
#define ARP_RANDOM 4
#define NARP 5

/* pages */
enum {
    PG_SYNTH, PG_OSC, PG_FILTER, PG_ENV, PG_MOD, PG_FX, PG_SEQ, PG_ARP, PG_PATCH, PG_TOOL, NPG
};

/* ------------------------------------------------------------- the presets --- */
/* the six VENA categories (roadmap section 6) */
#define CAT_KICK 0
#define CAT_BASS 1
#define CAT_LEAD 2
#define CAT_SCRATCH 3
#define CAT_FX 4
#define CAT_KIT 5
#define NCAT 6
static const char *const CAT_NAME[NCAT] = {"KICK", "BASS", "LEAD", "SCRATCH", "FX", "KIT"};

typedef struct {
    const char *name;
    uint8_t ratio_i;
    uint8_t idx;
    uint8_t grit;
    uint8_t sus;
    uint8_t cat;                        /* CAT_* */
    uint8_t wave;                       /* WAVE_* : the carrier */
    float boost;                        /* level trim: the 32 presets were measured quiet in the host audio test */
} preset_t;

static const float RATIO[] = {0.25f, 0.5f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 7.0f, 8.0f};
#define NRATIO ((int32_t)(sizeof RATIO / sizeof RATIO[0]))

static const preset_t PRE[] = {
    /* KICK - "Bazuki" (roadmap 6.1) */
    {"KIK-BAZUKA",     2,  96, 110,  36, CAT_KICK, WAVE_TRI, 4.4f},
    {"KIK-CHIPSY",     5,  40,  70,  24, CAT_KICK, WAVE_SQR, 3.5f},
    {"KIK-VENA",       3, 110,  90,  44, CAT_KICK, WAVE_SIN, 11.4f},
    {"KIK-SOUSNITSA",  1,  80, 100,  30, CAT_KICK, WAVE_SIN, 4.4f},
    /* BASS - "Plotnenkaya" (roadmap 6.2) */
    {"BAS-PLOTNENKAYA",1,  60,  92, 110, CAT_BASS, WAVE_SAW, 3.7f},
    {"BAS-UDALI SERUM",1,  88, 104,  96, CAT_BASS, WAVE_SAW, 3.6f},
    {"BAS-VENA",       2,  72,  84, 104, CAT_BASS, WAVE_SQR, 9.0f},
    {"BAS-CHIPSY",     5,  44,  76,  90, CAT_BASS, WAVE_SQR, 3.3f},
    {"BAS-MONSTR",     0,  52,  60, 120, CAT_BASS, WAVE_SAW, 2.8f},
    {"BAS-DIGI",       4,  96,  88,  84, CAT_BASS, WAVE_SQR, 3.3f},
    {"BAS-SKRETCH",    7,  64,  72,  70, CAT_BASS, WAVE_TRI, 8.7f},
    {"BAS-NOCH",       1,  40,  48, 127, CAT_BASS, WAVE_TRI, 2.8f},
    /* LEAD / DIGI (roadmap 6.3) */
    {"LID-DIGI",       6, 100,  80,  66, CAT_LEAD, WAVE_SAW, 2.8f},
    {"LID-VENA",       4, 112,  74,  72, CAT_LEAD, WAVE_SIN, 2.8f},
    {"LID-CHIPSY",     8,  36,  90,  58, CAT_LEAD, WAVE_SQR, 11.0f},
    {"LID-MOLOT",      3, 120, 118,  62, CAT_LEAD, WAVE_SAW, 4.6f},
    {"LID-POKA CHTO",  2,  50,  40,  88, CAT_LEAD, WAVE_TRI, 2.8f},
    {"LID-SKRETCH",    7,  84,  68,  50, CAT_LEAD, WAVE_SQR, 2.9f},
    {"PLAK-VENA",      5,  70,  46,  40, CAT_LEAD, WAVE_TRI, 8.3f},
    {"PLAK-DIGI",      6,  58,  60,  34, CAT_LEAD, WAVE_SQR, 3.0f},
    /* SCRATCH - "Skretchi" (roadmap 6.4) */
    {"SKRETCH-1",      3,  30, 120,  20, CAT_SCRATCH, WAVE_SQR, 4.2f},
    {"SKRETCH-2",      8,  64, 127,  16, CAT_SCRATCH, WAVE_SAW, 4.0f},
    {"SKRETCH-VENA",   2,  20, 110,  28, CAT_SCRATCH, WAVE_TRI, 10.2f},
    {"SKRETCH-CHIPSY", 6,  14, 100,  22, CAT_SCRATCH, WAVE_SQR, 3.3f},
    /* FX / PAD (roadmap 6.5) */
    {"FX-VZRYV",       7, 127,  90,   8, CAT_FX, WAVE_SIN, 3.0f},
    {"FX-VENA",        4, 118,  70, 100, CAT_FX, WAVE_TRI, 3.4f},
    {"PED-MONSTR",     3,  30,  30, 127, CAT_FX, WAVE_SIN, 5.6f},
    {"PED-NOCH",       1,  24,  20, 127, CAT_FX, WAVE_TRI, 2.8f},
    /* DRUM KITS - "Bazuki&Chipsy" (roadmap 6.6) */
    {"KIT-BAZUKI",     2,  90, 112,  40, CAT_KIT, WAVE_SQR, 4.6f},
    {"KIT-CHIPSY",     5,  48,  96,  32, CAT_KIT, WAVE_SQR, 4.0f},
    {"KIT-VENA",       3, 100,  86,  48, CAT_KIT, WAVE_SIN, 10.7f},
    {"KIT-SOUSNITSA",  1,  70, 104,  36, CAT_KIT, WAVE_TRI, 4.6f},
};
#define NPRE ((int32_t)(sizeof PRE / sizeof PRE[0]))

/* ------------------------------------------------------------ the projects --- */
/* the four VENA projects (roadmap section 6): tempo and the opening patch */
typedef struct {
    const char *name;
    uint8_t bpm;                        /* 40 .. 240 */
    uint8_t pre;                        /* a PRE[] index */
} project_t;
static const project_t PROJ[] = {
    {"BAZUKI&CHIPSY", 150, 0},
    {"VENA LIVE",     140, 2},
    {"DIGI CORE",     160, 1},
    {"SCRATCH LAB",    90, 3},
};
#define NPROJ ((int32_t)(sizeof PROJ / sizeof PROJ[0]))

static const char *const PAGE_NAME[NPG] = {
    "SYNTH", "OSC", "FILTER", "ENV", "MOD", "FX", "SEQ", "ARP", "PATCH", "ANAL TOOL"
};
static const char *const BTN_NAME[NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE",
                                         "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"};
static const char *const ENC_NAME[NE] = {"PATCH", "A", "B", "C", "D", "E", "F"};

/* ------------------------------------------------------------------ voice --- */
static volatile int32_t voice_note = -1;
static volatile int32_t voice_target_note = -1;
static volatile float voice_vel = 1.0f;
static volatile uint8_t voice_accent;
static float car_ph, mod_ph, sub_ph, tok_ph, tok_env, env, env_target;
static float gain_now, lfo_ph, cur_freq, want_freq;
static float flt1, flt2, flt1r, flt2r, drive_mem;
static int32_t recorded_note;            /* last key played, for sequencer recording */
static volatile uint32_t keys_held_mask; /* held keys + MIDI notes, for ARP */

static void note_on(int32_t note, uint32_t vel)
{
    voice_vel = (float)vel / 127.0f;
    voice_accent = vel > 100;
    recorded_note = note;
    if (voice_note < 0 || !set.glide) {
        car_ph = mod_ph = 0.0f;
        cur_freq = 440.0f * fm_exp2f((float)(note - 69) / 12.0f);
    }
    want_freq = 440.0f * fm_exp2f((float)(note - 69) / 12.0f);
    if (voice_note < 0)
        cur_freq = want_freq;
    voice_target_note = note;
    voice_note = note;
    tok_env = 1.0f;
    tok_ph = 0.0f;
    /* env starts rising; per-sample envelope below */
}
static void note_off(int32_t note)
{
    if (voice_note == note)
        voice_note = -1;
    if (voice_target_note == note)
        voice_target_note = -1;
}

/* ------------------------------------------------------------ sequencer --- */
#define SAMPLE_RATE 44100u
static uint32_t seq_play;                /* transport running */
static uint32_t seq_rec;                 /* record armed */
static uint32_t seq_step;                /* current step 0 .. NSTEP-1 */
static uint32_t seq_pat_pos;             /* which pattern is playing */
static uint32_t seq_tick;                /* samples into current step */
static uint32_t seq_step_ticks;          /* samples per step */
static uint32_t seq_gate_ticks;          /* samples note held */
static int32_t seq_note_playing = -1;    /* note the sequencer started */
static uint32_t seq_rec_write;           /* step-record cursor when stopped */
static uint32_t seq_rec_step_written;
static uint32_t pat_bank_scan;

/* arpeggiator */
static uint32_t arp_playing = 1;         /* keep */
static uint32_t arp_phase;               /* samples into arp slot */
static uint32_t arp_slot_ticks;
static uint32_t arp_index;               /* which held note / octave */
static int32_t arp_last_note = -1;
static uint32_t arp_dir;                 /* up/down for UPDOWN */
static uint32_t arp_rand = 0x12345678u;
static uint32_t key_held[32];            /* bitmask of held keys per word */
static uint32_t midi_held[32];

static void held_clear(void) { uint32_t i; for (i = 0; i < 32u; i++) { key_held[i] = 0; midi_held[i] = 0; } }
static void held_set(uint32_t *h, int32_t note, int on)
{
    uint32_t bit;
    if (note < 0 || note > 127) return;
    bit = (uint32_t)note & 31u;
    if (on) h[(uint32_t)note >> 5] |= 1u << bit; else h[(uint32_t)note >> 5] &= ~(1u << bit);
}
static int32_t held_collect(int32_t *out, int32_t max, int32_t oct_range)
{
    int32_t n = 0, note, o;
    for (note = 0; note < 108 && n < max; note++) {
        if ((key_held[(uint32_t)note >> 5] | midi_held[(uint32_t)note >> 5]) & (1u << ((uint32_t)note & 31u))) {
            for (o = 0; o <= oct_range && n < max; o++)
                if (note + 12 * o <= 108) out[n++] = note + 12 * o;
        }
    }
    return n;
}

static void seq_update_ticks(void)
{
    uint32_t bpm = (uint32_t)set.tempo + 40u;             /* tempo stored -40 */
    uint32_t num = SAMPLE_RATE * 60u;                      /* samples per quarter */
    uint32_t per16;                                        /* samples per sixteenth */
    if (bpm < 40u) bpm = 40u;
    if (bpm > 240u) bpm = 240u;
    per16 = num / (4u * bpm);
    {
        uint32_t rate = (uint32_t)set.seq_rate;            /* 0=1/16 1=1/8 2=1/32 3=1/16T */
        if (rate == 1u) per16 = per16 * 2u;
        else if (rate == 2u) per16 = per16 / 2u;
        else if (rate == 3u) per16 = per16 * 2u / 3u;
    }
    seq_step_ticks = per16 ? per16 : 1u;
    seq_gate_ticks = per16 * (uint32_t)set.seq_gate / 127u;
    if (!seq_gate_ticks) seq_gate_ticks = per16 / 8u;
    arp_slot_ticks = per16 / 2u;                           /* eighth notes; knob scales */
    {
        uint32_t r = (uint32_t)set.arp_rate * 3u / 127u;   /* 0..3 slower divisions */
        arp_slot_ticks = per16 << r;
    }
}
static void seq_step_off(void)
{
    if (seq_note_playing >= 0) { note_off(seq_note_playing); seq_note_playing = -1; }
}
static void seq_stop(void)
{
    seq_play = 0; seq_rec = 0; seq_step = 0; seq_tick = 0;
    seq_step_off();
    if (arp_last_note >= 0) { note_off(arp_last_note); arp_last_note = -1; }
    app_say("STOP", "");
}
void app_panic(void);                    /* fwd */

static void seq_start(uint32_t rec)
{
    seq_play = 1; seq_step = 0; seq_pat_pos = set.pat;
    seq_update_ticks();
    seq_tick = seq_step_ticks;
    if (rec) seq_rec = 1;
    app_say(rec ? "RECORD" : "PLAY", rec ? "PATTERN" : "PATTERN");
}

/* write a recorded note into the current pattern */
static void seq_rec_note(int32_t note, uint32_t vel, uint32_t accent_extra)
{
    uint32_t v;
    uint32_t st;
    uint16_t cell;
    if (note < 1 || note > 108) return;
    if (note > 108) note = 108;
    cell = (uint16_t)note;
    if (vel > 100 || accent_extra) cell |= STEP_ACCENT;
    if (seq_play) st = seq_step; else { st = seq_rec_write % NSTEP; seq_rec_write++; seq_rec_step_written = st; }
    v = (uint32_t)cell;
    set.steps[set.pat][st % NSTEP] = (uint16_t)v;
    set_dirty = 1;
    app_say("REC", "STEP");
}

static volatile uint32_t midi_last, midi_last_port, midi_count;
static void midi_in(void)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24;
        if (st != 0xF8u && st != 0xFEu) {
            midi_last = pkt;
            midi_last_port = (uint32_t)port;
            midi_count++;
        }
        if ((st & 0xF0u) == 0x90u && d2) {
            held_set(midi_held, (int32_t)d1, 1);
            if (!set.arp) note_on((int32_t)d1, d2);
            if (seq_rec && d1 >= 1u) seq_rec_note((int32_t)d1, d2, 0u);
        } else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u) {
            held_set(midi_held, (int32_t)d1, 0);
            if (!set.arp) note_off((int32_t)d1);
        }
    }
}

/* ---- inserted v2 render ---- */
#define FXCH_LEN 2048
#define FXECHO_LEN 11025
static int16_t fx_chorus[FXCH_LEN] PLAT_POOL;
static int16_t fx_echo[FXECHO_LEN * 2] PLAT_POOL;
static uint32_t fx_ch_w, fx_echo_w;
static uint32_t sample_cnt;

static float env_rate(float knob, float fast_ms, float slow_ms)
{
    float ms = fast_ms + (1.0f - knob) * (slow_ms - fast_ms);
    float a = ms * (float)SAMPLE_RATE / 1000.0f;
    if (a < 1.0f) a = 1.0f;
    return 1.0f / a;
}
static float osc_shape(float ph, int32_t wave)
{
    float t = ph - (float)(int32_t)ph;
    if (t < 0.0f) t += 1.0f;
    if (wave == WAVE_TRI) return t < 0.5f ? 4.0f * t - 1.0f : 3.0f - 4.0f * t;
    if (wave == WAVE_SAW) return 2.0f * t - 1.0f;
    if (wave == WAVE_SQR) return t < 0.5f ? 1.0f : -1.0f;
    return fm_sin_turns(t);
}
static float drive_shape(float x, float amount, int32_t type)
{
    float a = 1.0f + amount * 7.0f, y;
    if (type == DRIVE_HARD) { y = x * a; if (y > 1.0f) y = 1.0f; if (y < -1.0f) y = -1.0f; return y; }
    if (type == DRIVE_FUZZ) { float ax = x * a; return (ax >= 0.0f ? 1.0f : -1.0f) * fm_tanhf((ax >= 0.0f ? ax : -ax) * 3.0f) / 3.0f; }
    if (type == DRIVE_FOLD) { float ax = x * a * 0.5f; ax -= (float)(int32_t)(ax * 0.25f) * 4.0f; if (ax > 1.0f) ax = 2.0f - ax; if (ax < -1.0f) ax = -2.0f - ax; return ax; }
    return fm_tanhf(x * a);
}
static float flt_k;
static float flt_proc(float x, float *lp1, float *lp2, int32_t mode, float reso)
{
    float in = x - reso * 0.25f * (*lp1 - *lp2);
    *lp1 += flt_k * (in - *lp1);
    *lp2 += flt_k * (*lp1 - *lp2);
    if (mode == FILT_OFF) return x;
    if (mode == FILT_HP) return x - *lp1;
    if (mode == FILT_BP) return *lp1 - *lp2;
    return *lp2;
}

/* envelope stages */
#define ENV_OFF 0
#define ENV_ATTACK 1
#define ENV_DECAY 2
#define ENV_SUSTAIN 3
#define ENV_RELEASE 4
static int32_t env_stage;                /* voice envelope stage */
static int32_t prev_active;

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i;
    float grit = (float)set.grit * (1.0f / 127.0f);
    /* the host audio test found every preset quiet: a per-preset trim and the velocity curve */
    float gain = (float)master_q12 / 4096.0f * 8300000.0f
               * PRE[(uint32_t)set.pre % (uint32_t)NPRE].boost * voice_vel;
    float trim = 1.0f / (1.0f + grit * 2.0f);
    float knob_attack = (float)set.attack * (1.0f / 127.0f);
    float knob_decay = (float)set.sus * (1.0f / 127.0f);
    float knob_sustain = (float)set.sustain * (1.0f / 127.0f);
    float knob_release = (float)set.release * (1.0f / 127.0f);
    float lfo_rate_hz = 0.2f + (float)set.lfo_rate * (12.0f / 127.0f);
    float lfo_amt = (float)set.lfo_depth * (1.0f / 127.0f);
    float cutoff_base = (float)set.cutoff * (1.0f / 127.0f);
    float reso = (float)set.reso * (1.0f / 127.0f);
    float chorus_amt = (float)set.chorus * (1.0f / 127.0f);
    float delay_amt = (float)set.delay_amt * (1.0f / 127.0f);
    float reverb_amt = (float)set.reverb_amt * (1.0f / 127.0f);
    float sub_amt = (float)set.sub * (1.0f / 127.0f);
    float tok_amt = (float)set.tok * (1.0f / 127.0f);
    float idx_base = (float)set.idx * (1.2f / 127.0f);
    float ratio = RATIO[set.ratio_i % NRATIO];
    int32_t wave1 = set.wave1 % NWAVE, wave2 = set.wave2 % NWAVE;
    float atk_rate = env_rate(knob_attack, 1.0f, 250.0f);
    float dec_rate = env_rate(knob_decay, 30.0f, 2000.0f);
    float rel_rate = env_rate(knob_release, 30.0f, 3000.0f);
    float lfo_inc = lfo_rate_hz / (float)SAMPLE_RATE;
    int32_t lfo_dest = set.lfo_dest % NLFODEST;
    float glide_k = set.glide ? (1.0f - (float)set.glide * (0.0015f / 127.0f)) : 1.0f;

    midi_in();
    seq_update_ticks();

    for (i = 0; i < n; i++) {
        int32_t note = voice_note;
        int32_t active = note >= 0;
        float inc1 = 0.0f, inc2 = 0.0f, lfo, idx, cutoff, k, m, s, mono;
        float lfo_mod, pitch_mod, idx_mod, cutoff_mod, grit_mod;
        float sustain_level = knob_sustain;

        /* ---------------- envelope ---------------- */
        if (active) {
            if (!prev_active) env_stage = ENV_ATTACK;
            if (env_stage == ENV_ATTACK) {
                env += atk_rate * (1.05f - env);
                if (env >= 1.0f) { env = 1.0f; env_stage = ENV_DECAY; }
            } else if (env_stage == ENV_DECAY) {
                env += dec_rate * (sustain_level - env);
                if (env <= sustain_level + 0.001f) env_stage = ENV_SUSTAIN;
            } else if (env_stage == ENV_SUSTAIN) {
                env += (sustain_level - env) * 0.001f;
            } else {
                env_stage = ENV_ATTACK;
                env += atk_rate * (1.05f - env);
            }
        } else {
            if (prev_active) env_stage = ENV_RELEASE;
            if (env_stage == ENV_RELEASE) {
                env += rel_rate * (0.0f - env);
                if (env < 0.0005f) { env = 0.0f; env_stage = ENV_OFF; }
            }
        }
        prev_active = active;

        /* ---------------- modulation ---------------- */
        lfo_ph += lfo_inc; if (lfo_ph >= 1.0f) lfo_ph -= 1.0f;
        lfo = fm_sin_turns(lfo_ph);
        lfo_mod = lfo * lfo_amt;
        pitch_mod = lfo_dest == LFO_DEST_PITCH ? lfo_mod * 0.5f : 0.0f;
        idx_mod = lfo_dest == LFO_DEST_INDEX ? lfo_mod * idx_base : 0.0f;
        cutoff_mod = lfo_dest == LFO_DEST_CUTOFF ? lfo_mod * 0.5f : 0.0f;
        grit_mod = lfo_dest == LFO_DEST_GRIT ? lfo_mod * 0.5f : 0.0f;
        idx = idx_base + idx_mod; if (idx < 0.0f) idx = 0.0f;
        grit_mod = grit + grit_mod; if (grit_mod < 0.0f) grit_mod = 0.0f; if (grit_mod > 1.5f) grit_mod = 1.5f;

        /* ---------------- pitch ---------------- */
        if (active || env > 0.0005f) {
            if (note >= 0) want_freq = 440.0f * fm_exp2f(((float)(note - 69)) / 12.0f + pitch_mod);
            cur_freq += (want_freq - cur_freq) * (1.0f - glide_k);
            inc1 = cur_freq / (float)SAMPLE_RATE;
            inc2 = inc1 * ratio;
        }
        /* ---------------- oscillators + "TOK" + sub ---------------- */
        car_ph += inc1; if (car_ph >= 1.0f) car_ph -= 1.0f;
        mod_ph += inc2; if (mod_ph >= 1.0f) mod_ph -= 1.0f;
        sub_ph += inc1 * 0.5f; if (sub_ph >= 1.0f) sub_ph -= 1.0f;
        m = osc_shape(mod_ph, wave2) * idx;
        s = osc_shape(car_ph + m, wave1);
        s += sub_amt * fm_sin_turns(sub_ph) * 0.8f;
        tok_env *= 0.99955f;
        tok_ph += inc1 * (8.0f - tok_env * 6.0f); if (tok_ph >= 1.0f) tok_ph -= 1.0f;
        s += tok_amt * tok_env * (fm_sin_turns(tok_ph) + tok_env * 0.4f) * 1.5f;
        if (!active) { /* keep filters smooth on release */ }

        /* ---------------- filter ---------------- */
        cutoff = cutoff_base + cutoff_mod + env * 0.15f;
        if (cutoff < 0.02f) cutoff = 0.02f; if (cutoff > 1.05f) cutoff = 1.05f;
        /* cutoff knob 0..1 -> ~80Hz..9kHz */
        k = 1.0f - fm_exp2f(-6.28f * (80.0f * fm_exp2f(cutoff * 6.0f)) / (float)SAMPLE_RATE);
        if (k > 0.95f) k = 0.95f; if (k < 0.001f) k = 0.001f;
        flt_k = k;
        mono = flt_proc(s, &flt1, &flt2, set.filt % NFILT, reso);
        {
            float right = flt_proc(s, &flt1r, &flt2r, set.filt % NFILT, reso);
            (void)right;
        }

        /* ---------------- drive ---------------- */
        mono = drive_shape(mono * 0.7f, grit_mod, set.drive_type % NDRIVE) * trim;
        mono *= env;

        /* ---------------- FX: chorus + echo + reverb ---------------- */
        sample_cnt++;
        /* chorus */
        {
            int32_t rd;
            float wob = 8.0f + 8.0f * fm_sin_turns((float)(sample_cnt % SAMPLE_RATE) / (float)SAMPLE_RATE * 0.8f);
            float in16 = mono * 16000.0f;
            int32_t rpos;
            fx_chorus[fx_ch_w % FXCH_LEN] = (int16_t)in16;
            rd = (int32_t)(fx_ch_w % FXCH_LEN) - (int32_t)(wob + 12.0f);
            if (rd < 0) rd += FXCH_LEN;
            rpos = rd;
            mono = mono * (1.0f - chorus_amt * 0.5f) + chorus_amt * 0.5f * (float)fx_chorus[rpos] / 16000.0f;
            /* stereo image handled at output */
            fx_ch_w++;
        }
        /* echo + reverb shared */
        {
            float in16 = mono * 16000.0f;
            int32_t echo_rd = (int32_t)(fx_echo_w % FXECHO_LEN) - FXECHO_LEN / 4;
            int32_t rv1 = (int32_t)(fx_echo_w % FXECHO_LEN) - FXECHO_LEN * 3 / 10;
            int32_t rv2 = (int32_t)(fx_echo_w % FXECHO_LEN) - FXECHO_LEN * 5 / 10;
            int32_t rv3 = (int32_t)(fx_echo_w % FXECHO_LEN) - FXECHO_LEN * 7 / 10;
            float echoed, reverbed = 0.0f, fb;
            if (echo_rd < 0) echo_rd += FXECHO_LEN;
            if (rv1 < 0) rv1 += FXECHO_LEN;
            if (rv2 < 0) rv2 += FXECHO_LEN;
            if (rv3 < 0) rv3 += FXECHO_LEN;
            echoed = (float)fx_echo[echo_rd] / 16000.0f;
            reverbed = ((float)fx_echo[rv1] + (float)fx_echo[rv2] + (float)fx_echo[rv3]) / (16000.0f * 3.0f);
            fb = in16 + echoed * (delay_amt * 0.45f + reverb_amt * 0.35f) * 16000.0f;
            if (fb > 8000.0f) fb = 8000.0f; if (fb < -8000.0f) fb = -8000.0f;
            fx_echo[fx_echo_w % FXECHO_LEN] = (int16_t)fb;
            mono = mono + echoed * delay_amt * 0.5f + reverbed * reverb_amt * 0.4f;
            fx_echo_w++;
        }

        /* ---------------- out ---------------- */
        {
            float g = mono * gain * 1.1f;
            float wide = chorus_amt * 0.3f;
            lr[2 * i] = (int32_t)(g * (1.0f - wide * 0.3f));
            lr[2 * i + 1] = (int32_t)(g * (1.0f + wide * 0.3f));
        }

        /* ---------------- sequencer + arp clocking ---------------- */
        if (set.arp) {
            int32_t notes[32];
            int32_t nn = held_collect(notes, 32, (int32_t)set.arp_oct);
            if (!nn) {
                if (arp_last_note >= 0) { note_off(arp_last_note); arp_last_note = -1; }
            } else {
                arp_phase++;
                if (arp_phase >= arp_slot_ticks || arp_last_note < 0) {
                    int32_t pick;
                    if (arp_phase >= arp_slot_ticks) arp_phase = 0;
                    if (arp_last_note >= 0) { note_off(arp_last_note); arp_last_note = -1; }
                    if ((set.arp % NARP) == ARP_DOWN) { int32_t rev[32]; int32_t j; for (j = 0; j < nn; j++) rev[j] = notes[nn - 1 - j]; for (j = 0; j < nn; j++) notes[j] = rev[j]; }
                    pick = (int32_t)(arp_index % (uint32_t)nn);
                    if ((set.arp % NARP) == ARP_UPDOWN && nn > 1) {
                        int32_t cyc = 2 * (nn - 1);
                        int32_t q = (int32_t)(arp_index % (uint32_t)cyc);
                        pick = q < nn ? q : cyc - q;
                    } else if ((set.arp % NARP) == ARP_RANDOM) {
                        arp_rand = arp_rand * 1664525u + 1013904223u;
                        pick = (int32_t)((arp_rand >> 8) % (uint32_t)nn);
                    }
                    note_on(notes[pick], voice_accent ? 110u : 90u);
                    /* don't let the arp's own note_on... it sets voice; fine */
                    arp_last_note = notes[pick];
                    arp_index++;
                }
                /* release at half slot */
                if (arp_last_note >= 0 && arp_phase == arp_slot_ticks / 2u) { /* keep gate short */ }
            }
        }
        if (seq_play) {
            uint32_t len = (uint32_t)set.seq_len; if (!len || len > NSTEP) len = NSTEP;
            seq_tick++;
            /* seq_step_ticks per sixteenth; step rate scaling kept simple */
            if (seq_tick >= seq_step_ticks) {
                uint16_t cell;
                int32_t snote;
                seq_tick = 0;
                seq_step_off();
                cell = set.steps[set.pat][seq_step];
                snote = (int32_t)(cell & STEP_NOTE);
                if (snote > 0) {
                    uint32_t vel = (cell & STEP_ACCENT) ? 115u : 78u;
                    note_on(snote, vel);
                    seq_note_playing = snote;
                }
                seq_step = (seq_step + 1u) % len;
            }
            /* gate: release when past gate_ticks */
            if (seq_note_playing >= 0 && seq_tick >= seq_gate_ticks) seq_step_off();
            /* recorded notes overdub into current step; REC keeps armed */
        }
    }
}

void app_panic(void)
{
    voice_note = -1; voice_target_note = -1;
    env = 0.0f; env_stage = ENV_OFF;
    seq_play = 0; seq_rec = 0; seq_tick = 0; seq_step = 0;
    seq_step_off();
    if (arp_last_note >= 0) { note_off(arp_last_note); arp_last_note = -1; }
    flt1 = flt2 = flt1r = flt2r = 0.0f;
}

/* --------------------------------------------------------------- settings --- */
static void settings_defaults(void)
{
    set.magic = SET_MAGIC;
    set.octave = 0;
    set.pre = 0;
    set.ratio_i = PRE[0].ratio_i;
    set.idx = PRE[0].idx;
    set.grit = PRE[0].grit;
    set.sus = PRE[0].sus;
    set.page = 0;
    set.ble_off = 0;
    set.ver = SET_VER;
    /* v2 defaults; overwritten by preset_load for sound knobs */
    set.attack = 8; set.release = 40; set.sustain = 96; set.cutoff = 96;
    set.reso = 20; set.filt = FILT_LP; set.sub = 32; set.tok = 20;
    set.lfo_rate = 32; set.lfo_depth = 12; set.lfo_dest = LFO_DEST_PITCH;
    set.drive_type = DRIVE_SOFT; set.chorus = 20; set.delay_amt = 15; set.reverb_amt = 25;
    set.glide = 0; set.osc2_ratio = 2; set.osc2_level = 32;
    set.wave1 = WAVE_SIN; set.wave2 = WAVE_SIN;
    set.tempo = 120 - 40; set.seq_len = NSTEP; set.seq_rate = 0; set.seq_gate = 80;
    set.arp = 0; set.arp_rate = 40; set.arp_oct = 1; set.pat = 0; set.proj = 0;
    held_clear();
}

static void settings_load(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC
        || set.ver != SET_VER
        || set.octave < -2 || set.octave > 2 || set.pre >= NPRE || set.ratio_i >= NRATIO
        || set.idx > 127u || set.grit > 127u || set.sus > 127u || set.page >= NPG || set.ble_off > 1u
        || set.attack > 127u || set.release > 127u || set.sustain > 127u || set.cutoff > 127u
        || set.reso > 127u || set.filt >= NFILT || set.sub > 127u || set.tok > 127u
        || set.lfo_rate > 127u || set.lfo_depth > 127u || set.lfo_dest >= NLFODEST
        || set.drive_type >= NDRIVE || set.chorus > 127u || set.delay_amt > 127u || set.reverb_amt > 127u
        || set.glide > 127u || set.osc2_ratio >= NRATIO || set.osc2_level > 127u
        || set.wave1 >= NWAVE || set.wave2 >= NWAVE
        || set.seq_len < 1u || set.seq_len > NSTEP || set.seq_rate > 3u || set.seq_gate > 127u
        || set.arp >= NARP || set.arp_rate > 127u || set.arp_oct > 2u || set.pat >= NPAT
        || set.proj >= NPROJ)
        settings_defaults();
}

void app_init(void) { settings_load(); }

static void preset_load(uint32_t i)
{
    uint8_t a, b, c, d;
    if (i >= (uint32_t)NPRE) return;
    set.pre = (uint8_t)i;
    a = PRE[i].ratio_i; b = PRE[i].idx; c = PRE[i].grit; d = PRE[i].sus;
    set.ratio_i = a;
    set.idx = b;
    set.grit = c;
    set.sus = d;
    /* derive the rest of the patch sensibly from the four classic knobs */
    set.attack = (uint8_t)(d / 8u);
    set.sustain = (uint8_t)(64u + d / 4u > 127u ? 127u : 64u + d / 4u);
    set.release = (uint8_t)(d / 3u);
    set.cutoff = (uint8_t)(64u + (127u - c) / 2u);
    set.reso = (uint8_t)(c / 2u);
    set.filt = (i % 3u) ? FILT_LP : FILT_OFF;
    set.sub = (uint8_t)(i % 2u ? 32u : 55u);
    set.tok = (uint8_t)(c / 3u);
    set.lfo_rate = (uint8_t)(24u + i * 3u % 80u);
    set.lfo_depth = (uint8_t)(i * 5u % 60u);
    set.lfo_dest = (uint8_t)(i % NLFODEST);
    set.drive_type = (uint8_t)(i % NDRIVE);
    set.chorus = (uint8_t)(i * 7u % 90u);
    set.delay_amt = (uint8_t)(i * 5u % 70u);
    set.reverb_amt = (uint8_t)(i * 9u % 80u);
    set.osc2_ratio = a;
    set.osc2_level = (uint8_t)(b / 2u);
    set.wave1 = PRE[i].wave;
    set.wave2 = (uint8_t)((PRE[i].wave + 1u) % NWAVE);
    set_dirty = 1;
}

static void project_apply(uint32_t i)
{
    if (i >= (uint32_t)NPROJ) return;
    set.proj = (uint8_t)i;
    preset_load(PROJ[i].pre);
    set.tempo = (uint8_t)(PROJ[i].bpm - 40u);
    set.pat = (uint8_t)(i % NPAT);
    set_dirty = 1;
    app_say("PROJECT", PROJ[i].name);
}

static uint32_t seq_edit_step;               /* which step the SEQ page edits */

/* --------------------------------------------------------------------- UI --- */
static struct {
    char msg[2][24];
    uint32_t msg_until;
    uint32_t keys, btn;
    uint8_t vel[NKEYS], prs[NKEYS];
    int32_t last_key;
    uint32_t rec_t;
    uint32_t play_t;
    uint8_t play_held;
    int32_t turns[NE];
    uint32_t turned_at[NE];
    uint32_t glitch_until;              /* the page change's tear, a few frames */
    uint8_t redraw;
} ui;

/* ------------------------------------------- ANAL AUDIO furniture (1-bit) --- */
#define C_ACID 0xCFE0u              /* #c8ff00 in RGB565: events only, never decoration */

static int32_t text_is(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

/* a DLC strip that runs right to left inside [x, x+w]; per glyph, so it clips */
static void marquee_x(int32_t x, int32_t y, int32_t w, const char *s, uint32_t phase, uint16_t c)
{
    uint32_t i, n = 0;
    int32_t ox;
    char ch[2] = {0, 0};
    while (s[n]) n++;
    if (!n) return;
    ox = x - (int32_t)(phase % (uint32_t)(text_w(&FONT_XS, s) + (uint32_t)w));
    for (i = 0; i < n; i++) {
        int32_t cw;
        ch[0] = s[i];
        cw = text_w(&FONT_XS, ch);
        if (ox >= x && ox + cw <= x + w)
            cv_text(ox, y, &FONT_XS, ch, c);
        ox += cw;
    }
}

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void octave_text(char *t)
{
    t[0] = set.octave < 0 ? '-' : '+';
    t[1] = (char)('0' + (set.octave < 0 ? -set.octave : set.octave));
    t[2] = 0;
}

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on()) {
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

int vena_ble_off(void) { return set.ble_off; }

static void octave_step(int32_t d)
{
    int32_t o = clamp(set.octave + d, -2, 2);
    char t[4];
    if (o == set.octave)
        return;
    voice_note = -1;
    set.octave = (int8_t)o;
    set_dirty = 1;
    octave_text(t);
    app_say("OCTAVE", t);
}

static const char *arp_name(uint32_t a)
{
    if (a == ARP_UP) return "UP";
    if (a == ARP_DOWN) return "DOWN";
    if (a == ARP_UPDOWN) return "UPDOWN";
    if (a == ARP_RANDOM) return "RANDOM";
    return "OFF";
}
static void page_go(uint32_t p)
{
    if (p == PG_FX && set.page == PG_FX) p = PG_SYNTH;
    if (p == PG_ARP && set.page == PG_ARP) p = PG_SYNTH;
    if (p == PG_SEQ && set.page == PG_SEQ) p = PG_SYNTH;
    set.page = (uint8_t)p;
    set_dirty = 1;
    ui.glitch_until = plat_ms() + 120u;
    app_say("PAGE", PAGE_NAME[set.page]);
}
static void save_settings(void)
{
    if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
        set_dirty = 0;
        app_say("SAVED", "SETTINGS + PATTERNS");
    } else app_say("SAVE", "FAILED");
}
static void ble_toggle(void)
{
    set.ble_off = (uint8_t)!set.ble_off;
    set_dirty = 1;
    plat_ble_enable(!set.ble_off);
    app_say("BLUETOOTH", set.ble_off ? "OFF" : "ON");
}

static void knob_say(const char *name, int32_t val, int32_t maxv)
{
    char t[12];
    if (maxv > 0) { int_text(val * 100 / maxv, t); app_say(name, t); } else app_say(name, "");
}
static void knob127(uint8_t *v, int32_t e, const char *name, int32_t step)
{
    int32_t n = (int32_t)*v + step * e;
    if (n < 0) n = 0; if (n > 127) n = 127;
    *v = (uint8_t)n; set_dirty = 1;
    knob_say(name, n, 127);
}
static void knob_choice(uint8_t *v, int32_t e, const char *name, int32_t count)
{
    int32_t n = (int32_t)*v + e;
    if (n < 0) n = 0; if (n >= count) n = count - 1;
    *v = (uint8_t)n; set_dirty = 1;
    knob_say(name, n, count - 1);
}
static void knob_ratio(uint8_t *v, int32_t e, const char *name)
{
    int32_t n = (int32_t)*v + e;
    if (n < 0) n = 0; if (n >= NRATIO) n = NRATIO - 1;
    *v = (uint8_t)n; set_dirty = 1;
    knob_say(name, n, NRATIO - 1);
}
static const char *wave_name(uint32_t w)
{
    if (w == WAVE_TRI) return "TRI"; if (w == WAVE_SAW) return "SAW"; if (w == WAVE_SQR) return "SQUARE"; return "SINE";
}
static const char *filt_name(uint32_t f)
{
    if (f == FILT_HP) return "HIGHPASS"; if (f == FILT_BP) return "BANDPASS"; if (f == FILT_LP) return "LOWPASS"; return "CLEAN";
}
static const char *drive_name(uint32_t d)
{
    if (d == DRIVE_HARD) return "HARD"; if (d == DRIVE_FUZZ) return "FUZZ"; if (d == DRIVE_FOLD) return "FOLD"; return "SOFT";
}
static const char *lfo_dest_name(uint32_t d)
{
    if (d == LFO_DEST_INDEX) return "FM INDEX"; if (d == LFO_DEST_CUTOFF) return "CUTOFF"; if (d == LFO_DEST_GRIT) return "DRIVE"; return "PITCH";
}

static void knob_turn(int32_t knob, int32_t e)
{
    uint32_t page = set.page % NPG;
    switch (page) {
    case PG_SYNTH:
        if (knob == 0) knob_ratio(&set.ratio_i, e, "RATIO");
        else if (knob == 1) knob127(&set.idx, e, "INDEX", 4);
        else if (knob == 2) knob127(&set.grit, e, "GRIT", 4);
        else if (knob == 3) knob127(&set.sus, e, "DECAY", 4);
        else if (knob == 4) knob127(&set.sub, e, "SUB", 4);
        else knob127(&set.tok, e, "TOK", 4);
        break;
    case PG_OSC:
        if (knob == 0) { knob_choice(&set.wave1, e, "WAVE1", NWAVE); app_say("WAVE1", wave_name(set.wave1)); }
        else if (knob == 1) { knob_choice(&set.wave2, e, "WAVE2", NWAVE); app_say("WAVE2", wave_name(set.wave2)); }
        else if (knob == 2) { knob_ratio(&set.ratio_i, e, "FM RATIO"); }
        else if (knob == 3) knob127(&set.osc2_level, e, "FM LEVEL", 4);
        else if (knob == 4) knob127(&set.idx, e, "FM INDEX", 4);
        else knob127(&set.grit, e, "GRIT", 4);
        break;
    case PG_FILTER:
        if (knob == 0) knob127(&set.cutoff, e, "CUTOFF", 4);
        else if (knob == 1) knob127(&set.reso, e, "RESONANCE", 4);
        else if (knob == 2) { knob_choice(&set.filt, e, "FILTER", NFILT); app_say("FILTER", filt_name(set.filt)); }
        else if (knob == 3) { knob_choice(&set.drive_type, e, "DRIVE", NDRIVE); app_say("DRIVE", drive_name(set.drive_type)); }
        else if (knob == 4) knob127(&set.grit, e, "DRIVE AMT", 4);
        else knob127(&set.cutoff, e, "CUTOFF", 4);
        break;
    case PG_ENV:
        if (knob == 0) knob127(&set.attack, e, "ATTACK", 4);
        else if (knob == 1) knob127(&set.sus, e, "DECAY", 4);
        else if (knob == 2) knob127(&set.sustain, e, "SUSTAIN", 4);
        else if (knob == 3) knob127(&set.release, e, "RELEASE", 4);
        else if (knob == 4) knob127(&set.glide, e, "GLIDE", 4);
        else knob127(&set.cutoff, e, "CUTOFF", 4);
        break;
    case PG_MOD:
        if (knob == 0) knob127(&set.lfo_rate, e, "LFO RATE", 4);
        else if (knob == 1) knob127(&set.lfo_depth, e, "LFO DEPTH", 4);
        else if (knob == 2) { knob_choice(&set.lfo_dest, e, "LFO DEST", NLFODEST); app_say("DEST", lfo_dest_name(set.lfo_dest)); }
        else if (knob == 3) knob127(&set.lfo_depth, e, "LFO DEPTH", 4);
        break;
    case PG_FX:
        if (knob == 0) knob127(&set.chorus, e, "CHORUS", 4);
        else if (knob == 1) knob127(&set.delay_amt, e, "DELAY", 4);
        else if (knob == 2) knob127(&set.reverb_amt, e, "REVERB", 4);
        else if (knob == 3) knob127(&set.grit, e, "DRIVE", 4);
        else if (knob == 4) knob127(&set.cutoff, e, "CUTOFF", 4);
        break;
    case PG_SEQ: {
        uint16_t *cell = &set.steps[set.pat][seq_edit_step % NSTEP];
        int32_t st = (int32_t)(*cell & STEP_NOTE);
        if (knob == 0) {   /* select step */
            int32_t n = (int32_t)seq_edit_step + e;
            while (n < 0) n += NSTEP; n %= NSTEP; seq_edit_step = (uint32_t)n;
            app_say("STEP", "SELECT");
        } else if (knob == 1) {  /* note */
            int32_t n = st + e;
            if (n < 0) n = 0; if (n > 108) n = 108;
            *cell = (uint16_t)((*cell & ~STEP_NOTE) | (uint32_t)n); set_dirty = 1;
        } else if (knob == 2) {  /* accent */
            if (e > 0) *cell |= STEP_ACCENT; else if (e < 0) *cell &= (uint16_t)~STEP_ACCENT; set_dirty = 1;
        } else if (knob == 3) {  /* slide */
            if (e > 0) *cell |= STEP_SLIDE; else if (e < 0) *cell &= (uint16_t)~STEP_SLIDE; set_dirty = 1;
        } else if (knob == 4) {  /* pattern */
            int32_t n = (int32_t)set.pat + e; if (n < 0) n = 0; if (n >= NPAT) n = NPAT - 1;
            set.pat = (uint8_t)n; set_dirty = 1;
        } else {  /* length */
            int32_t n = (int32_t)set.seq_len + e; if (n < 1) n = 1; if (n > NSTEP) n = NSTEP;
            set.seq_len = (uint8_t)n; set_dirty = 1;
        }
        break;
    }
    case PG_ARP:
        if (knob == 0) { int32_t n = (int32_t)set.tempo + e; if (n < 0) n = 0; if (n > 200) n = 200; set.tempo = (uint8_t)n; set_dirty = 1; app_say("TEMPO", "BPM"); }
        else if (knob == 1) knob127(&set.arp_rate, e, "ARP RATE", 4);
        else if (knob == 2) { int32_t n = (int32_t)set.arp_oct + e; if (n < 0) n = 0; if (n > 2) n = 2; set.arp_oct = (uint8_t)n; set_dirty = 1; }
        else if (knob == 3) knob_choice(&set.arp, e, "ARP MODE", NARP);
        else if (knob == 4) { int32_t n = (int32_t)set.seq_rate + e; if (n < 0) n = 0; if (n > 3) n = 3; set.seq_rate = (uint8_t)n; set_dirty = 1; }
        else if (knob == 5) knob127(&set.seq_gate, e, "GATE", 4);
        break;
    case PG_PATCH:
        /* SELECT picks preset; knobs tweak current patch's classic four */
        if (knob == 0) knob_ratio(&set.ratio_i, e, "RATIO");
        else if (knob == 1) knob127(&set.idx, e, "INDEX", 4);
        else if (knob == 2) knob127(&set.grit, e, "GRIT", 4);
        else if (knob == 3) knob127(&set.sus, e, "DECAY", 4);
        else if (knob == 5) {
            int32_t n = ((int32_t)set.proj + e) % NPROJ;
            if (n < 0) n += NPROJ;
            project_apply((uint32_t)n);
        }
        break;
    case PG_TOOL:
        /* the joke page still wiggles real knobs */
        if (knob == 0) knob127(&set.idx, e, "HUM", 4);
        else if (knob == 1) knob127(&set.grit, e, "BLOOD", 4);
        else if (knob == 2) knob127(&set.sus, e, "FLIES", 4);
        else if (knob == 3) knob127(&set.reverb_amt, e, "CHINA?", 4);
        break;
    default: break;
    }
}
static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;
    touch_poll();
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k, v;
        int32_t note = 53 + (int32_t)k + 12 * set.octave;
        if ((keys & bit) && !(ui.keys & bit)) {
            v = touch_vel(k);
            ui.vel[k] = (uint8_t)v;
            ui.prs[k] = 0;
            ui.last_key = (int32_t)k;
            held_set(key_held, note, 1);
            if (!set.arp) note_on(note, v);
            if (seq_rec && note >= 1) seq_rec_note(note, v, 0u);
            plat_midi_send(0x09u | 0x90u << 8 | (uint32_t)note << 16 | v << 24, TO_USB | TO_BLE);
        } else if (!(keys & bit) && (ui.keys & bit)) {
            ui.prs[k] = 0;
            held_set(key_held, note, 0);
            if (!set.arp) note_off(note);
            plat_midi_send(0x08u | 0x80u << 8 | (uint32_t)note << 16, TO_USB | TO_BLE);
        } else if ((keys & bit) && touch_pressure(k) != ui.prs[k]) {
            ui.prs[k] = touch_pressure(k);
            ui.redraw = 1;
            plat_midi_send(0x0Au | 0xA0u << 8 | (uint32_t)note << 16 | (uint32_t)ui.prs[k] << 24, TO_USB | TO_BLE);
        }
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        if (k == B_OCTDN) octave_step(-1);
        else if (k == B_OCTUP) octave_step(1);
        else if (k == B_FX) { page_go(PG_FX); }      /* FX page; FX again returns */
        else if (k == B_SEL) { page_go(PG_SYNTH); }
        else if (k == B_HOME) { page_go(PG_SYNTH); }
        else if (k == B_ENV) { page_go(PG_ENV); }
        else if (k == B_LFO) { page_go(PG_MOD); }
        else if (k == B_EDIT) { if (set.page == PG_FX || set.page == PG_TOOL) page_go(PG_TOOL); else page_go(PG_OSC); }
        else if (k == B_GLO) { ble_toggle(); }        /* was: mystery button; Bluetooth */
        else if (k == B_SAVE) { save_settings(); }
        else if (k == B_ARP) {
            set.arp = (uint8_t)((set.arp + 1u) % NARP);
            if (set.arp == 0u) { if (arp_last_note >= 0) { note_off(arp_last_note); arp_last_note = -1; } }
            else arp_index = 0u;
            set_dirty = 1;
            app_say("ARP", arp_name(set.arp));
            page_go(PG_ARP);
        } else if (k == B_SEQ) { page_go(PG_SEQ); }
        else if (k == B_PLAY) {
            ui.play_t = plat_ms(); ui.play_held = 1u;
        } else if (k == B_REC) {
            /* record arm / disarm; transport starts with PLAY */
            seq_rec ^= 1u;
            if (seq_rec && !seq_play) { /* step-record mode */ seq_rec_write = seq_step; }
            app_say("REC", seq_rec ? "ARMED" : "OFF");
        }
    }
    /* PLAY short = start/stop, long = panic; PLAY while recording stops */
    if (ui.play_held) {
        if (btn >> B_PLAY & 1u) {
            if (plat_ms() - ui.play_t >= 800u) {
                ui.play_held = 0u;
                app_panic();
                app_say("PANIC", "SILENCE");
            }
        } else {
            ui.play_held = 0u;
            if (plat_ms() - ui.play_t < 800u) {
                if (seq_play) seq_stop();
                else seq_start(0u);   /* REC armed separately */
            } else {
                /* long press already panicked */
            }
        }
    }
    for (k = 0; k < NE; k++) {
        char t[12];
        if ((e = plat_enc((int)k)) == 0)
            continue;
        ui.turns[k] += e;
        ui.turned_at[k] = plat_ms();
        ui.redraw = 1;
        (void)t;
        if (k == EN_SELECT) {
            int32_t p = ((int32_t)set.pre + e) % NPRE;
            if (p < 0) p += NPRE;
            preset_load((uint32_t)p);
            app_say("PATCH", PRE[p].name);
        } else {
            knob_turn((int32_t)k - EN_ALGO, e);   /* knob roles after PATCH */
        }
    }
    if (keys != ui.keys || btn != ui.btn)
        ui.redraw = 1;
    ui.keys = keys;
    ui.btn = btn;
    plat_glow(1);
    plat_leds(btn | (set_dirty ? 1u << B_SAVE : 0u), keys);
}

void app_input_only(void) { input(); }

/* ------------------------------------------------------------------- paint --- */
static void rivet(int32_t x, int32_t y)
{
    cv_rect(x, y, 3, 3, C_GRAY);
    cv_rect(x + 1, y + 1, 1, 1, C_HI);
}

static void rails(int32_t y0, int32_t h)
{
    /* Called once per screen strip; cv_rect coordinates are strip-local. */
    cv_rect(0, 0, 2, h, C_AMB);
    cv_rect(238, 0, 2, h, C_AMB);
    if (!y0) {
        cv_rect(0, 0, 240, 2, C_AMB);
        rivet(5, 5);
        rivet(232, 5);
        rivet(120, 3);
    }
    if (y0 + h >= 240) {
        cv_rect(0, h - 2, 240, 2, C_AMB);
        rivet(5, h - 8);
        rivet(232, h - 8);
    }
}

static void key_cell(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t k, uint16_t off)
{
    int32_t v, p;
    cv_rect(x, y, w, h, off);
    if (!(ui.keys >> k & 1u))
        return;
    v = (ui.vel[k] * h + 126) / 127;
    p = (ui.prs[k] * h + 126) / 127;
    cv_rect(x, y + h - v, w, v, C_HI);
    if (p)
        cv_rect(x + 1, y + h - p, w - 2, p, C_WHITE);
}

static void bar(int32_t x, int32_t y, int32_t w, const char *label, uint32_t val, const char *text)
{
    uint32_t fill;
    cv_text(x, y, &FONT_XS, label, C_GRAY);
    cv_rect(x + 48, y + 3, w, 7, C_LINE);
    fill = val * (uint32_t)w / 100u;
    if (fill > (uint32_t)w)
        fill = (uint32_t)w;
    cv_rect(x + 48, y + 3, (int32_t)fill, 7, C_HI);
    cv_text(x + 52 + w, y, &FONT_XS, text, C_AMB);
}

static void scope(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t i, px, py, cx, cy;
    float ratio = RATIO[set.ratio_i % NRATIO];
    float idx = (float)set.idx * (0.45f / 127.0f);
    cv_rect(x, y, w, h, C_LINE);
    cv_rect(x + 1, y + 1, w - 2, h - 2, C_BLACK);
    cv_line(x + 1, y + h / 2, x + w - 2, y + h / 2, C_DIM);
    px = 0;
    py = 0;
    for (i = 0; i <= w - 4; i++) {
        float t = (float)i * (3.0f / (float)w);
        float s = fm_sin_turns(t * ratio + fm_sin_turns(t) * idx);
        cx = x + 2 + i;
        cy = y + h / 2 - (int32_t)(s * (float)(h / 2 - 4));
        if (i)
            cv_line(px, py, cx, cy, C_HI);
        px = cx;
        py = cy;
    }
}

static void synth_head(void)
{
    uint32_t pg = set.page % NPG;
    cv_text(11, 9, &FONT_B, APP_NAME, C_AMB);     /* one pixel of blood, down-right */
    cv_text(10, 8, &FONT_B, APP_NAME, C_WHITE);
    cv_text(150, 8, &FONT_XS, PAGE_NAME[pg], C_AMB);
    /* transport lights: acid means the box is doing something */
    cv_text(210, 14, &FONT_XS, seq_rec ? "REC" : seq_play ? "PLAY" : "STOP",
            seq_rec ? C_ACID : seq_play ? C_WHITE : C_HI);
    cv_text(10, 30, &FONT_S, PRE[set.pre].name, C_HI);
    if (set_dirty) cv_text(12 + text_w(&FONT_S, PRE[set.pre].name), 32, &FONT_XS, "*", C_ACID);
    /* category, pattern + step */
    cv_text(148, 32, &FONT_XS, CAT_NAME[PRE[set.pre].cat], C_AMB);
    { char t[12]; int_text((int32_t)set.pat + 1, t); cv_text(190, 32, &FONT_XS, t, C_GRAY); }
}

static void synth_body(void)
{
    char t[24];
    uint32_t now = plat_ms();
    scope(10, 0, 220, 58);
    int_text((int32_t)(RATIO[set.ratio_i % NRATIO] * 100.0f), t);
    bar(10, 66, 70, "RATIO", (uint32_t)set.ratio_i * 100u / (uint32_t)(NRATIO - 1), t);
    int_text(set.idx * 100 / 127, t);
    bar(10, 83, 70, "INDEX", set.idx * 100u / 127u, t);
    int_text(set.grit * 100 / 127, t);
    bar(10, 100, 70, "GRIT", set.grit * 100u / 127u, t);
    /* the ANAL AUDIO column: a running DLC strip, a progress bar, the count */
    cv_text(158, 64, &FONT_XS, "NEW DLC", C_ACID);
    marquee_x(158, 76, 72, "BAZUKI&CHIPSY * 4 PACKS * ", now / 45u, C_HI);
    cv_rect(158, 90, 72, 6, C_LINE);
    cv_rect(158, 90, 44, 6, C_ACID);
    cv_text(158, 97, &FONT_XS, "32 PRESETS", C_GRAY);
    /* the Winamp footer: what the box really plays */
    { const char *st = "44.1kHz 24bit STEREO"; int32_t w = text_w(&FONT_XS, st);
      cv_text((240 - w) / 2, 108, &FONT_XS, st, C_GRAY); }
}

static void synth_keys(void)
{
    char t[24];
    uint32_t i, pct = plat_master() * 100u / 4096u;
    static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;
    for (i = 0; i < 16u; i++)
        key_cell(8 + (int32_t)i * 14, 12, 13, 34, WK[i], C_DIM);
    for (i = 0; i < 11u; i++) {
        static const uint8_t AT[11] = {0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14};
        key_cell(8 + (int32_t)AT[i] * 14 + 8, 2, 11, 24, BK[i], C_LINE);
    }
    octave_text(t);
    cv_text(8, 51, &FONT_XS, "OCT", C_GRAY);
    cv_text(30, 51, &FONT_XS, t, C_HI);
    cv_text(52, 51, &FONT_XS, "VOL", C_GRAY);
    cv_rect(76, 53, 44, 6, C_LINE);
    cv_rect(76, 53, (int32_t)(pct * 44u / 100u), 6, C_AMB);
    int_text((int32_t)pct, t);
    text_cat(t, "%");
    cv_text(124, 51, &FONT_XS, t, C_GRAY);
    cv_text(176, 51, &FONT_XS, plat_ble_connected() ? "BLE ON" : "BLE --", C_GRAY);
}

static void fx_head(void)
{
    cv_text(10, 8, &FONT_B, "ANAL TOOL", C_WHITE);
    cv_text(10, 30, &FONT_S, "ZOPODAVKA", C_HI);
}

static void fx_body(void)
{
    char t[24];
    int_text(set.idx * 100 / 127, t);
    bar(10, 4, 80, "HUM", set.idx * 100u / 127u, t);
    int_text(set.grit * 100 / 127, t);
    bar(10, 22, 80, "BLOOD", set.grit * 100u / 127u, t);
    int_text(set.sus * 100 / 127, t);
    bar(10, 40, 80, "FLIES", set.sus * 100u / 127u, t);
    int_text(set.reverb_amt * 100 / 127, t);
    bar(10, 58, 80, "CHINA?", set.reverb_amt * 100u / 127u, t);
    cv_rect(10, 72, 220, 44, C_LINE);
    cv_rect(11, 73, 218, 42, C_BLACK);
    cv_text(18, 92, &FONT_S, "SEND DATA", C_WHITE);
    cv_text(120, 92, &FONT_S, "TO CHINA?", C_HI);
}

static void fx_foot(void)
{
    char t[24];
    octave_text(t);
    cv_text(10, 20, &FONT_XS, "FX PAGE: TURN GRIT / DECAY", C_GRAY);
    cv_text(10, 34, &FONT_XS, "PRESS FX AGAIN: SYNTH", C_GRAY);
    cv_text(10, 52, &FONT_XS, "OCT", C_GRAY);
    cv_text(32, 52, &FONT_XS, t, C_HI);
    cv_text(150, 52, &FONT_XS, "ANAL TOOL V1.0", C_GRAY);
}

static void pbar(uint32_t y, const char *label, uint8_t v, const char *txt)
{
    char num[12];
    if (!txt) { int_text(v * 100 / 127, num); txt = num; }
    bar(10, (int32_t)y, 110, label, v * 100u / 127u, txt);
}
static void pchoice(uint32_t y, const char *label, const char *val)
{
    cv_text(10, (int32_t)y, &FONT_XS, label, C_GRAY);
    cv_text(58, (int32_t)y, &FONT_XS, val, C_AMB);
}
static const char *note_name(int32_t note, char *buf)
{
    static const char *NAMES[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    int32_t oct, n12;
    if (note <= 0) { buf[0] = '-'; buf[1] = 0; return buf; }
    n12 = note % 12; oct = note / 12 - 1;
    buf[0] = NAMES[n12][0]; 
    if (NAMES[n12][1]) { buf[1] = NAMES[n12][1]; buf[2] = (char)('0' + (oct < 0 ? 0 : oct > 9 ? 9 : oct)); buf[3] = 0; }
    else { buf[1] = (char)('0' + (oct < 0 ? 0 : oct > 9 ? 9 : oct)); buf[2] = 0; }
    return buf;
}
static void page_generic(const char *l0, uint8_t v0, const char *l1, uint8_t v1,
                         const char *l2, uint8_t v2, const char *l3, uint8_t v3)
{
    pbar(4, l0, v0, 0); pbar(24, l1, v1, 0); pbar(44, l2, v2, 0); pbar(64, l3, v3, 0);
}
static uint32_t boot_at;
static int splash_up = 1;

static void splash_draw(void)
{
    int32_t w;
    const int32_t cx = 120;
    cv_begin(240, 144, C_BLACK);
    /* inverted masthead; restore the perimeter rails afterward */
    cv_rect(4, 4, 232, 20, C_AMB);
    w = text_w(&FONT_XS, "ANAL AUDIO x FM-1");
    cv_text((240 - w) / 2, 9, &FONT_XS, "ANAL AUDIO x FM-1", C_BLACK);
    rails(0, 144);
    /* the 1-bit skull: a cranium, two sockets, a nose and the teeth */
    cv_rect(cx - 16, 34, 32, 24, C_HI);
    cv_rect(cx - 11, 41, 8, 8, C_BLACK);
    cv_rect(cx + 3, 41, 8, 8, C_BLACK);
    cv_rect(cx - 3, 52, 6, 4, C_BLACK);
    cv_rect(cx - 10, 58, 20, 8, C_HI);
    cv_rect(cx - 6, 58, 1, 8, C_BLACK);
    cv_rect(cx - 1, 58, 1, 8, C_BLACK);
    cv_rect(cx + 4, 58, 1, 8, C_BLACK);
    w = text_w(&FONT_L, "VENA");
    cv_text((240 - w) / 2 - 1, 73, &FONT_L, "VENA", C_AMB); /* shadow: left + down */
    cv_text((240 - w) / 2, 72, &FONT_L, "VENA", C_HI);      /* bone, on top */
    w = text_w(&FONT_S, "1.0");
    cv_text((240 - w) / 2, 100, &FONT_S, "1.0", C_AMB);
    {   /* FREE FW * poka chto: bone words, one blinking acid event */
        const char *a = "FREE FW", *b = "poka chto";
        int32_t wa = text_w(&FONT_XS, a);
        int32_t wb = text_w(&FONT_XS, b);
        int32_t ws = text_w(&FONT_XS, "*");
        int32_t space = text_w(&FONT_XS, " ");
        int32_t start = (240 - (wa + space + ws + space + wb)) / 2;
        int32_t star = start + wa + space;
        cv_text(start, 118, &FONT_XS, a, C_HI);
        cv_text(star, 118, &FONT_XS, "*", ((plat_ms() / 400u) & 1u) ? C_ACID : C_DIM);
        cv_text(star + ws + space, 118, &FONT_XS, b, C_HI);
    }
    cv_rect(60, 132, 120, 2, C_AMB);
    cv_blit(0, 0);
    cv_begin(240, 96, C_BLACK);
    rails(144, 96);
    {   /* CRT raster: a 1 px rule every third row, nearly black */
        int32_t sy;
        for (sy = 6; sy < 90; sy += 3)
            cv_rect(4, sy, 232, 1, C_LINE);
    }
    w = text_w(&FONT_XS, "44.1kHz 24bit STEREO");
    cv_text((240 - w) / 2, 4, &FONT_XS, "44.1kHz 24bit STEREO", C_GRAY);
    w = text_w(&FONT_XS, "2-OP FM / 32 PRESETS / 16 STEPS");
    cv_text((240 - w) / 2, 20, &FONT_XS, "2-OP FM / 32 PRESETS / 16 STEPS", C_DIM);
    /* the Winamp position bar */
    cv_rect(50, 40, 140, 10, C_LINE);
    cv_rect(52, 42, 96, 6, C_AMB);
    w = text_w(&FONT_XS, "DO NOT INSERT INTRAVENOUSLY");
    cv_text((240 - w) / 2, 62, &FONT_XS, "DO NOT INSERT INTRAVENOUSLY", C_AMB);
    cv_blit(0, 144);
}

void app_splash(void) { splash_draw(); }

static void page_body(void)
{
    uint32_t pg = set.page % NPG;
    char t[24], num[12];
    switch (pg) {
    case PG_OSC:
        pchoice(4, "WAVE1", wave_name(set.wave1));
        pchoice(20, "WAVE2", wave_name(set.wave2));
        pbar(40, "FM RATIO", (uint8_t)(set.ratio_i * 127 / (NRATIO - 1)), 0);
        pbar(56, "FM LEVEL", set.osc2_level, 0);
        pbar(72, "FM INDEX", set.idx, 0);
        pbar(88, "GRIT", set.grit, 0);
        (void)num; (void)t;
        break;
    case PG_FILTER:
        pbar(4, "CUTOFF", set.cutoff, 0); pbar(24, "RESONANCE", set.reso, 0);
        pchoice(46, "FILTER", filt_name(set.filt)); pchoice(60, "DRIVE TYPE", drive_name(set.drive_type));
        pbar(78, "DRIVE", set.grit, 0);
        break;
    case PG_ENV:
        pbar(4, "ATTACK", set.attack, 0); pbar(24, "DECAY", set.sus, 0);
        pbar(44, "SUSTAIN", set.sustain, 0); pbar(64, "RELEASE", set.release, 0);
        pbar(84, "GLIDE", set.glide, 0); pbar(104, "CUTOFF", set.cutoff, 0);
        break;
    case PG_MOD:
        pbar(4, "LFO RATE", set.lfo_rate, 0); pbar(24, "LFO DEPTH", set.lfo_depth, 0);
        pchoice(48, "LFO DEST", lfo_dest_name(set.lfo_dest));
        pbar(66, "FM INDEX", set.idx, 0); pbar(86, "GRIT", set.grit, 0);
        break;
    case PG_FX:
        pbar(4, "CHORUS", set.chorus, 0); pbar(24, "DELAY", set.delay_amt, 0);
        pbar(44, "REVERB", set.reverb_amt, 0); pbar(64, "DRIVE", set.grit, 0); pbar(84, "CUTOFF", set.cutoff, 0);
        break;
    case PG_SEQ: {
        uint32_t s;
        int32_t i;
        uint32_t len = set.seq_len ? set.seq_len : NSTEP;
        for (s = 0; s < NSTEP; s++) {
            int32_t x = (int32_t)(s % 8u) * 29, y = (int32_t)(s / 8u) * 55 + 4;
            uint16_t cell = set.steps[set.pat][s];
            int32_t snote = (int32_t)(cell & STEP_NOTE);
            uint16_t col;
            uint16_t frame;
            if (s == seq_step && seq_play) col = C_HI;       /* playing stays still */
            else if (s == seq_edit_step)
                col = ((plat_ms() / 400u) & 1u) ? C_HI : C_AMB;
            else col = C_LINE;
            frame = s < len ? col : C_DIM;
            cv_rect(x, y, 27, 50, frame);
            if (snote > 0) {
                char nm[8];
                note_name(snote, nm);
                cv_text(x + 2, y + 6, &FONT_XS, nm, cell & STEP_ACCENT ? C_WHITE : C_HI);
                if (cell & STEP_SLIDE) cv_text(x + 2, y + 30, &FONT_XS, "~", C_AMB);
                if (cell & STEP_ACCENT) cv_text(x + 18, y + 30, &FONT_XS, "!", C_WHITE);
            } else cv_text(x + 9, y + 18, &FONT_XS, ".", C_DIM);
            int_text((int32_t)s + 1, num); cv_text(x + 2, y + 41, &FONT_XS, num, C_GRAY);
            (void)i;
        }
        break;
    }
    case PG_ARP:
        pbar(4, "TEMPO", set.tempo, 0); pbar(24, "ARP RATE", set.arp_rate, 0); pbar(44, "OCTAVES", (uint8_t)(set.arp_oct * 63), 0);
        pchoice(66, "ARP MODE", arp_name(set.arp));
        { static const char *RATES[4] = {"1/16","1/8","1/32","1/16T"}; pchoice(80, "RATE DIV", RATES[set.seq_rate % 4u]); }
        pbar(96, "GATE", set.seq_gate, 0);
        { char b[12]; int_text((int32_t)set.tempo + 40, b); pchoice(112, "BPM", b); }
        break;
    case PG_PATCH: {
        int32_t i, cur = (int32_t)set.pre;
        cv_text(10, 2, &FONT_S, PRE[cur].name, C_HI);
        cv_text(10, 14, &FONT_XS, CAT_NAME[PRE[cur].cat], C_AMB);
        int_text(cur + 1, num);
        cv_text(150, 4, &FONT_XS, num, C_GRAY); cv_text(172, 4, &FONT_XS, "/", C_GRAY);
        { char tot[12]; int_text(NPRE, tot); cv_text(180, 4, &FONT_XS, tot, C_GRAY); }
        /* the next four patches, as in a browser */
        for (i = 1; i <= 4; i++) {
            int32_t idx = cur + i, y = 30 + i * 14;
            if (idx < 0 || idx >= NPRE) continue;
            cv_text(12, y, &FONT_XS, PRE[idx].name, C_DIM);
        }
        /* the VENA project (roadmap section 6) */
        cv_text(10, 96, &FONT_XS, "PROJECT", C_GRAY);
        cv_text(70, 96, &FONT_XS, PROJ[set.proj].name, C_HI);
        cv_text(10, 108, &FONT_XS, "K4: NEXT PROJECT", C_DIM);
        break;
    }
    case PG_TOOL:
        fx_body();
        break;
    case PG_SYNTH:
    default:
        synth_body();
        break;
    }
    /* redraw synth_body region stray */ (void)t;
}

static void draw(void)
{
    uint32_t now = plat_ms();
    if (splash_up) {
        splash_draw();
        return;
    }
    cv_begin(240, 48, C_BLACK);
    synth_head();
    rails(0, 48);
    if (now < ui.msg_until) {
        int32_t x;
        int32_t save_failed = (text_is(ui.msg[0], "SAVE") && text_is(ui.msg[1], "FAILED")) ||
                              text_is(ui.msg[0], "SAVE FAILED");
        uint16_t mc = text_is(ui.msg[0], "SAVED") ? C_ACID : save_failed ? C_AMB : C_WHITE;
        /* 224x18 toast, one inset frame; transport above it stays visible. */
        cv_rect(8, 26, 224, 18, C_AMB);
        cv_rect(9, 27, 222, 16, C_BLACK);
        cv_rect(9, 27, 222, 1, C_LINE);
        cv_rect(9, 42, 222, 1, C_LINE);
        cv_rect(9, 27, 1, 16, C_LINE);
        cv_rect(230, 27, 1, 16, C_LINE);
        cv_text(12, 29, &FONT_XS, ui.msg[0], mc);
        x = 12 + text_w(&FONT_XS, ui.msg[0]);
        cv_text(x + 6, 29, &FONT_XS, ui.msg[1], C_HI);
    }
    cv_blit(0, 0);
    cv_begin(240, 120, C_BLACK);
    page_body();
    if (now < ui.glitch_until) {          /* 1-2 frames of VHS tear, then gone */
        int32_t k = (int32_t)((ui.glitch_until - now) / 40u) & 3;
        cv_rect(0, 16 + k * 26, 240, 3, C_AMB);
        cv_rect(0, 92 - k * 14, 240, 2, C_ACID);
    }
    rails(48, 120);
    cv_blit(0, 48);
    cv_begin(240, 72, C_BLACK);
    synth_keys();
    rails(168, 72);
    cv_blit(0, 168);
}

void app_ui_init(void)
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = 1;
}

void app_frame(void)
{
    static uint32_t last_pct, last_midi;
    static uint32_t last_dlc, last_seq_blink, last_boot_blink;
    static int last_glitch_active;
    uint32_t i, now = plat_ms(), pct = plat_master() * 100u / 4096u;
    uint32_t dlc_phase = now / 45u, blink_phase = now / 400u;
    int glitch_active;
    if (!boot_at)
        boot_at = now + 1u;
    if (splash_up && now >= boot_at && now - boot_at >= 1600u) {
        splash_up = 0;
        ui.redraw = 1;
    }
    input();
    if (ann_on()) {
        ann_tick(now);
    }
    for (i = 0; i < NE; i++)
        if (ui.turned_at[i] && now - ui.turned_at[i] >= 300u) {
            ui.turned_at[i] = 0;
            ui.redraw = 1;
        }
    if (midi_count != last_midi) {
        last_midi = midi_count;
        ui.redraw = 1;
    }
    if (pct != last_pct || (ui.msg_until && now >= ui.msg_until)) {
        last_pct = pct;
        if (now >= ui.msg_until)
            ui.msg_until = 0;
        ui.redraw = 1;
    }

    /* Stepped animation only: schedule frames when a phase changes. */
    if (splash_up) {
        if (blink_phase != last_boot_blink) {
            last_boot_blink = blink_phase;
            ui.redraw = 1;
        }
    } else {
        if (set.page == PG_SYNTH && dlc_phase != last_dlc) {
            last_dlc = dlc_phase;
            ui.redraw = 1;
        }
        if (set.page == PG_SEQ && blink_phase != last_seq_blink) {
            last_seq_blink = blink_phase;
            ui.redraw = 1;
        }
    }
    glitch_active = !splash_up && ui.glitch_until && now < ui.glitch_until;
    if (glitch_active || last_glitch_active)
        ui.redraw = 1;
    if (ui.glitch_until && !glitch_active)
        ui.glitch_until = 0;
    last_glitch_active = glitch_active;

    if (ui.redraw) {
        ui.redraw = 0;
        draw();
    }
}

int app_file_busy(void) { return 0; }
void app_file_changed(uint32_t obj)
{
    if (obj != OBJ_SETTINGS)
        return;
    settings_load();
    set_dirty = 0;
    ui.redraw = 1;
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "patch"))
        *got = set.pre;
    else if (!strcmp(what, "idx"))
        *got = set.idx;
    else if (!strcmp(what, "grit"))
        *got = set.grit;
    else if (!strcmp(what, "page"))
        *got = set.page;
    else if (!strcmp(what, "octave"))
        *got = set.octave;
    else if (!strcmp(what, "note"))
        *got = voice_note;
    else if (!strcmp(what, "midi"))
        *got = (int)midi_count;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "vel"))
        *got = ui.vel[ui.last_key];
    else if (!strcmp(what, "prs"))
        *got = ui.prs[ui.last_key];
    else if (!strncmp(what, "turns", 5))
        *got = ui.turns[atoi(what + 5) % NE];
    else if (!strcmp(what, "lastst"))
        *got = (int)(midi_last >> 8 & 0xFFu);
    else
        return 0;
    return 1;
}
#endif
