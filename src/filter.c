#include "filter.h"

void ma_init(MovingAverage *ma, size_t window)
{
    if (window < 1u) {
        window = 1u;
    }
    if (window > MA_MAX_WINDOW) {
        window = MA_MAX_WINDOW;
    }
    ma->window = window;
    ma_reset(ma);
}

void ma_reset(MovingAverage *ma)
{
    ma->index = 0u;
    ma->count = 0u;
    for (size_t i = 0u; i < MA_MAX_WINDOW; i++) {
        ma->samples[i] = 0.0f;
    }
}

float ma_update(MovingAverage *ma, float value)
{
    ma->samples[ma->index] = value;
    ma->index = (ma->index + 1u) % ma->window;
    if (ma->count < ma->window) {
        ma->count++;
    }

    /* Summing again each time (instead of a running sum) avoids float drift;
     * the window is small, so this is cheap. */
    float sum = 0.0f;
    for (size_t i = 0u; i < ma->count; i++) {
        sum += ma->samples[i];
    }
    return sum / (float)ma->count;
}

void lp_init(LowPass *lp, float alpha)
{
    if (alpha < 0.0f) {
        alpha = 0.0f;
    }
    if (alpha > 1.0f) {
        alpha = 1.0f;
    }
    lp->alpha = alpha;
    lp->value = 0.0f;
    lp->initialized = false;
}

float lp_update(LowPass *lp, float value)
{
    if (!lp->initialized) {
        lp->value = value;
        lp->initialized = true;
    } else {
        lp->value += lp->alpha * (value - lp->value);
    }
    return lp->value;
}
