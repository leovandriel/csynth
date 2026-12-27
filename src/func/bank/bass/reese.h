#ifndef CSYNTH_REESE_H
#define CSYNTH_REESE_H

#include "../../effect/distortion.h"
#include "../../filter/filters.h"
#include "../../gen/gens.h"

/** Sustained detuned saws. Sweep the low-pass cutoff in Hz to expose
 * the moving harmonics. Leave room below them for a separate sub. */
Func *reese_create(Func *frequency, Func *cutoff)
{
    Func *lower = saw(mul_(.987, frequency));
    Func *upper = saw(mul_(1.013, frequency));
    Func *center = mul_(.36, saw(frequency));
    Func *buzz = distortion_(1.2, mul_(.45, add(lower, center, upper)));
    // Filter the saw edges before they reach the high-pass filter, even
    // when the note starts between coefficient updates.
    return highpass_(95, .72, lowpass(cutoff, _(.9), buzz));
}

#endif // CSYNTH_REESE_H
