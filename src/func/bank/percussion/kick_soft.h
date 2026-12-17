#ifndef CSYNTH_KICK_SOFT_H
#define CSYNTH_KICK_SOFT_H

#include "../../filter/envelopes.h"
#include "../../filter/filters.h"
#include "../../gen/gens.h"

/** @brief A soft kick. A firmer touch (0 to 1) raises the initial pitch and volume. */
Func *kick_soft_create(Func *touch)
{
    // The head drops in pitch while a higher resonance rings at a steady pitch.
    Func *start = add_(106, mul_(36, touch));
    Func *pitch = decay_from_env(_(.018), start, _(66));
    Func *head = decay_(.075, sine(pitch));
    Func *ring = decay_(.044, sine_(148));
    Func *drum = add(head, mul_(.36, ring));
    return mul(touch, smooth_(0, .001, distortion_(.4, drum)));
}

#endif // CSYNTH_KICK_SOFT_H
