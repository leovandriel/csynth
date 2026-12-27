#ifndef CSYNTH_GUITAR_H
#define CSYNTH_GUITAR_H

#include "../../effect/distortion.h"
#include "../../filter/filters.h"
#include "../../gen/gens.h"

/** A soft Karplus–Strong pluck. The low-pass cutoff follows the note. */
Func *guitar_soft(Func *frequency, Func *decay)
{
    return lpf(frequency, karplus_strong(frequency, decay));
}

Func *guitar_soft_(Func *frequency, double decay) { return guitar_soft(frequency, _(decay)); }

/** A harder pick. Clip the string before rolling off the high frequencies. */
Func *guitar_pick(Func *frequency)
{
    Func *string = karplus_strong_(frequency, .6);
    Func *pick = clamp_(-1, 1, mul_(10, string));
    return lpf(mul_(.5, frequency), pick);
}

/** Drive the root, fifth and octave together so they interact in the distortion.
 * The fifth is a ratio to the root (1.5 for a pure fifth). Decay is in seconds. */
Func *guitar_power_chord(Func *root, Func *fifth, Func *decay_time)
{
    Func *chord = add(sine(root), sine(mul(fifth, root)), sine(mul_(2, root)));
    Func *drive = distortion_(1.55, chord);
    return decay(decay_time, lowpass_(2050, .72, drive));
}

Func *guitar_power_chord_(Func *root, double fifth, double decay_time)
{
    return guitar_power_chord(root, _(fifth), _(decay_time));
}

#endif // CSYNTH_GUITAR_H
