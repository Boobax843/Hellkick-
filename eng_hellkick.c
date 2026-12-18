/* HELLKICK - standalone one-shot kick engine for FELUCCA / M-VAVE FM-1.
 * First implementation draft: independent oscillator, pitch drop, body, click and drive.
 * It deliberately does not reuse DRUM's lane/GM machinery.
 */

#define HK_START_INC 0x01EB851Eu    /* approx. 180 Hz at 24 kHz */
#define HK_END_INC   0x008DFEA2u    /* approx. 52 Hz at 24 kHz */

static void hellkick_note_on(track_t *t, voice_t *v)
{
    (void)t;
    v->ph[0] = 0;
    v->s[0] = 0;                    /* sample age */
    v->s[1] = (int32_t)HK_START_INC;
    v->s[2] = 0;                    /* reserved for future punch transient state */
    v->env_out = v->vel * 258;
}

/* The kick owns its hit envelope. A key release must not cut off the bass tail. */
static int32_t hellkick_amp(track_t *t, voice_t *v, int32_t adsr)
{
    uint32_t age = (uint32_t)v->s[0];
    uint32_t decay = (uint32_t)clamp(t->p[P_E1], 0, 127);
    uint32_t length = 3000u + decay * 150u;       /* 125 ms .. 925 ms */
    int32_t level;
    (void)adsr;
    if (!v->active || age >= length) {
        v->active = v->gate = 0;
        v->stage = 0;
        v->env = 0;
        return 0;
    }
    /* curved, deterministic decay; Q15. */
    level = 32767 - (int32_t)((age * 32767u) / length);
    level = mulq15(level, level);
    v->env = 1 << 24;
    return level;
}

static void hellkick_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t i;
    int32_t pitch = clamp(p[P_E0], 0, 127);       /* PITCH: amount of the initial drop */
    int32_t body = clamp(p[P_E2], 0, 127);        /* BODY */
    int32_t click = clamp(p[P_E3], 0, 127);       /* CLICK */
    int32_t drive = clamp(p[P_E4], 0, 127);      /* DRIVE */
    int32_t punch = clamp(p[P_E5], 0, 127);       /* PUNCH: attack emphasis */
    int32_t dist = clamp(p[P_E6], 0, 127);        /* DIST: extra saturation */
    int32_t level = clamp(p[P_E7], 0, 127);
    uint32_t sweep = 500u + (uint32_t)pitch * 18u; /* 0.5 .. 2.8k samples */
    uint32_t top_inc = HK_END_INC + ((HK_START_INC - HK_END_INC) * (uint32_t)pitch) / 127u;
    int32_t gain = 4096 + drive * 48 + dist * 32;

    if (n > CTL)
        n = CTL;
    for (i = 0; i < n; i++) {
        uint32_t age = (uint32_t)v->s[0];
        uint32_t inc;
        int32_t s, fundamental, harmonic, transient = 0;
        int32_t sweep_q15 = age < sweep ? (int32_t)(((sweep - age) * 32767u) / sweep) : 0;
        /* Exponential-like pitch fall, from roughly 180 Hz toward 52 Hz. */
        inc = HK_END_INC + ((top_inc - HK_END_INC) >> 15) * (uint32_t)sweep_q15;
        v->ph[0] += inc;
        fundamental = sine_i(v->ph[0]);
        harmonic = sine_i(v->ph[0] * 2u);
        s = fundamental + (int32_t)(((int64_t)harmonic * (body * 3 + 32)) / 512);
        /* Short noise-like click from a high-frequency phase component, shaped by a fast window. */
        if (age < 180u && click) {
            uint32_t cph = v->ph[0] * (7u + (uint32_t)click / 12u);
            transient = (sine_i(cph) * (int32_t)(180u - age) * click) / (180 * 127);
        }
        /* Add punch at the front without turning the whole kick into a click. */
        if (age < 240u)
            s += (int32_t)(((int64_t)fundamental * punch * (240u - age)) / (240 * 180));
        s += transient;
        if (gain > 4096)
            s = softclip((s * gain) >> 12);
        s = (s * level) / 127;
        out[i] += voice_amp(s, m, i) << 1;
        v->s[0] = (int32_t)(age + 1u);
    }
}

static const preset_t HELLKICK_PRESETS[] = {
    {"HELLKICK", {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 127, 0}, 0, 0, FX(0, 0, 0, 0), 0},
};

static const engine_t ENG_HELLKICK = {
    .name = "HELLKICK",
    .page_title = {"KICK", "TONE"},
    .edit = {
        {"PITCH", F_PCT, 0, 127, 80, 0, 0},
        {"DECAY", F_PCT, 0, 127, 76, 0, 0},
        {"BODY",  F_PCT, 0, 127, 88, 0, 0},
        {"CLICK", F_PCT, 0, 127, 24, 0, 0},
        {"DRIVE", F_PCT, 0, 127, 72, 0, 0},
        {"PUNCH", F_PCT, 0, 127, 96, 0, 0},
        {"DIST",  F_PCT, 0, 127, 48, 0, 0},
        {"LEVEL", F_PCT, 0, 127, 110, 0, 0},
    },
    .presets = HELLKICK_PRESETS,
    .npresets = NELEM(HELLKICK_PRESETS),
    .note_on = hellkick_note_on,
    .render = hellkick_render,
    .amp = hellkick_amp,
    .knob = {P_E0, P_E1, P_E2, P_E4},
    .poly = 1,
    .oneshot = 1,
};
