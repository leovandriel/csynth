#ifndef CSYNTH_BANDLIMITED_H
#define CSYNTH_BANDLIMITED_H

#include <math.h>
#include <stddef.h>

// Cap the work for very low pitches. At 44.1 kHz, Nyquist takes over above 10.77 Hz.
#define BANDLIMITED_MAX_HARMONIC 2048

// A square wave starts at a rising edge and contains only odd harmonics.
static inline double bandlimited_square_weight(size_t n)
{
    return n % 2 ? 4 / (M_PI * (double)n) : 0;
}

// The saw starts halfway up the ramp, so the signs alternate.
static inline double bandlimited_saw_weight(size_t n)
{
    return (n % 2 ? 2 : -2) / (M_PI * (double)n);
}

#endif // CSYNTH_BANDLIMITED_H
