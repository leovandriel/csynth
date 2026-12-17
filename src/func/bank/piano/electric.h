#ifndef CSYNTH_ELECTRIC_H
#define CSYNTH_ELECTRIC_H

#include "../../filter/envelopes.h"
#include "../../filter/filters.h"
#include "../../gen/gens.h"

/** @brief Play a tine electric piano. A firmer touch (0 to 1) adds brightness. */
Func *electric_create(Func *frequency, Func *touch)
{
    // TODO(leo): Revisit which parts of the strike and decay could stand alone
    // as simpler operations useful in other instruments.

    // The fundamental outlasts the slightly sharp octave.
    Func *body = decay_(1.25, sine(frequency));
    Func *octave = decay_(.56, sine(mul_(2.006, frequency)));
    Func *tap = decay_(.018, lpf_(1800, white()));

    // A firmer strike brings out the octave and the tap.
    Func *tine = add(mul_(.38, octave), mul_(.16, tap));
    Func *tone = add(body, mul(touch, tine));
    return mul(touch, smooth_(0, .003, distortion_(.35, tone)));
}

#endif // CSYNTH_ELECTRIC_H
