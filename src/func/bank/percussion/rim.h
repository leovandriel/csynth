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

/** A tunable wooden rim. The two resonances move together, the edge stays bright. */
Func *rim_wood(Func *frequency)
{
    Func *body = damped_sine(frequency, _(.026));
    Func *ring = damped_sine(mul_(1.64, frequency), _(.012));
    Func *edge = damped_noise_band_(2350, 1.2, .011);
    return add(mul_(.42, add(body, mul_(.46, ring))), edge);
}

Func *rim_wood_(double frequency) { return rim_wood(_(frequency)); }

#endif // CSYNTH_RIM_H
