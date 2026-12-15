#ifndef CSYNTH_PIANO_H
#define CSYNTH_PIANO_H

#include "../filter/envelopes.h"
#include "../filter/filters.h"
#include "../gen/gens.h"

/** @brief Play a tine electric piano. A firmer touch (0 to 1) adds brightness. */
Func *piano_electric_touch(Func *frequency, Func *touch)
{
    // TODO: Revisit which parts of the strike and decay could stand alone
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

/** @brief Play an electric piano note with a fixed touch. */
Func *piano_electric_touch_(Func *frequency, double touch)
{
    return piano_electric_touch(frequency, _(touch));
}

/** @brief Play a single electric piano note with a medium touch. */
Func *piano_electric(Func *frequency)
{
    return piano_electric_touch_(frequency, .7);
}

#endif // CSYNTH_PIANO_H
