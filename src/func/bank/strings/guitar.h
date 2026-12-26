#ifndef CSYNTH_GUITAR_H
#define CSYNTH_GUITAR_H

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

#endif // CSYNTH_GUITAR_H
