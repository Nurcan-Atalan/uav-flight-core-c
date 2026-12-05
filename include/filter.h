#ifndef FILTER_H
#define FILTER_H

#include <stdbool.h>
#include <stddef.h>

/*
 * Simple sensor filters with fixed memory (no dynamic allocation).
 */

/* ---- moving average over the last N samples ---- */
#define MA_MAX_WINDOW 32u

typedef struct {
    float samples[MA_MAX_WINDOW];
    size_t window;  /* number of samples averaged (1..MA_MAX_WINDOW) */
    size_t index;   /* next write position */
    size_t count;   /* valid samples so far (<= window) */
} MovingAverage;

/* window is clamped to 1..MA_MAX_WINDOW */
void  ma_init(MovingAverage *ma, size_t window);
/* Add a sample and return the current average (of the samples available so far). */
float ma_update(MovingAverage *ma, float value);
void  ma_reset(MovingAverage *ma);

/* ---- first-order low-pass (exponential smoothing) ---- */
typedef struct {
    float alpha;       /* 0..1, higher = follows the input faster */
    float value;
    bool  initialized;
} LowPass;

/* alpha is clamped to 0..1 */
void  lp_init(LowPass *lp, float alpha);
/* The first sample initialises the filter, so there is no start-up jump from 0. */
float lp_update(LowPass *lp, float value);

#endif /* FILTER_H */
