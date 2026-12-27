#ifndef CSYNTH_HIHAT_H
#define CSYNTH_HIHAT_H

#include "../../envelope/envelopes.h"
#include "../../filter/filters.h"

/** A stick strike followed by two clusters of ringing metal. A loose
 * pedal lets the plates ring longer. Decay is in seconds. */
Func *hihat_create(Func *touch, Func *decay_time)
{
    Func *stick = smooth_(.012, 0, noise_band_(5200, 1.1));
    Func *plates = add(noise_band_(6840, 9), noise_band_(9370, 12));
    Func *air = highpass_(10200, .72, white());
    Func *ring = decay(decay_time, add(plates, mul(touch, air)));
    return mul(touch, add(mul_(.35, stick), mul_(.62, ring)));
}

#endif // CSYNTH_HIHAT_H
