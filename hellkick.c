
#include <stdint.h>
#include <math.h>

#define HELLKICK_PI 3.14159265358979323846f
#define HELLKICK_SAMPLE_RATE 44100.0f

typedef struct {
    float phase;
    float frequency;
    float start_frequency;
    float end_frequency;
    float pitch_decay;
    float amplitude;
    float amplitude_decay;
    float click;
    float click_decay;
    float output;
    int active;
} hellkick_t;

void hellkick_init(hellkick_t *kick)
{
    kick->phase = 0.0f;
    kick->frequency = 50.0f;
    kick->start_frequency = 180.0f;
    kick->end_frequency = 45.0f;
    kick->pitch_decay = 0.995f;
    kick->amplitude = 0.0f;
    kick->amplitude_decay = 0.9995f;
    kick->click = 0.0f;
    kick->click_decay = 0.90f;
    kick->output = 0.0f;
    kick->active = 0;
}

void hellkick_trigger(hellkick_t *kick)
{
    kick->phase = 0.0f;
    kick->frequency = kick->start_frequency;
    kick->amplitude = 1.0f;
    kick->click = 0.8f;
    kick->active = 1;
}

float hellkick_process(hellkick_t *kick)
{
    float sample;
    float body;
    float transient;

    if (!kick->active)
        return 0.0f;

    body = sinf(kick->phase) * kick->amplitude;

    transient = kick->click;

    sample = body + transient;

    kick->phase +=
        2.0f * HELLKICK_PI *
        kick->frequency / HELLKICK_SAMPLE_RATE;

    if (kick->phase >= 2.0f * HELLKICK_PI)
        kick->phase -= 2.0f * HELLKICK_PI;

    kick->frequency =
        kick->end_frequency +
        (kick->frequency - kick->end_frequency)
        * kick->pitch_decay;

    kick->amplitude *= kick->amplitude_decay;
    kick->click *= kick->click_decay;

    if (kick->amplitude < 0.0001f)
    {
        kick->amplitude = 0.0f;
        kick->active = 0;
    }

    kick->output = sample;

    return sample;
}
