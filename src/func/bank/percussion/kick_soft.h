#ifndef CSYNTH_KICK_SOFT_H
#define CSYNTH_KICK_SOFT_H

#include "../../effect/distortion.h"
#include "../../envelope/envelopes.h"
#include "../../filter/filters.h"
#include "../../gen/gens.h"

/** @brief A soft kick. A firmer touch (0 to 1) raises the initial pitch and volume. */
Func *kick_soft_create(Func *touch)
{
    // The head drops in pitch while a higher resonance rings at a steady pitch.
    Func *start = add_(106, mul_(36, touch));
    Func *pitch = decay_from_env(_(.018), start, _(66));
    Func *head = damped_sine(pitch, _(.075));
    Func *ring = damped_sine_(148, .044);
    Func *drum = add(head, mul_(.36, ring));
    return mul(touch, fade_in_(.001, distortion_(.4, drum)));
}

#endif // CSYNTH_KICK_SOFT_H
