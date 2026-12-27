#ifndef CSYNTH_RIM_H
#define CSYNTH_RIM_H

#include "../../envelope/envelopes.h"
#include "../../filter/filters.h"

/** @brief A rim hit with two short resonances and a noisy tail. Touch ranges from 0 to 1. */
Func *rim_create(Func *touch)
{
    Func *ring = add(damped_sine_(478, .018), damped_sine_(917, .009));
    Func *tail = damped_noise_band_(2300, .85, .058);
    return mul(mul_(.3, touch), add(ring, tail));
}

#endif // CSYNTH_RIM_H
