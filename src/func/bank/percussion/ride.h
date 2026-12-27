#ifndef CSYNTH_RIDE_H
#define CSYNTH_RIDE_H

#include "../../envelope/envelopes.h"
#include "../../filter/filters.h"

/** @brief A ride cymbal with a bright ping over a longer wash of noise. Touch ranges from 0 to 1. */
Func *ride_create(Func *touch)
{
    Func *ping = add(sine_(821), mul_(.42, sine_(1277)));
    Func *wash = add(noise_band_(4230, 8), noise_band_(7950, 5));
    return mul(touch, add(mul_(.22, decay_(.09, ping)), decay_(.16, wash)));
}

#endif // CSYNTH_RIDE_H
