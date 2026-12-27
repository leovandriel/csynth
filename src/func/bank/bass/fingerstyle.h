#ifndef CSYNTH_FINGERSTYLE_H
#define CSYNTH_FINGERSTYLE_H

#include "../../effect/distortion.h"
#include "../../envelope/envelopes.h"
#include "../../filter/filters.h"
#include "../../gen/gens.h"
#include "../strings/pluck.h"

/**
 * @brief Play a finger-plucked electric bass. A firmer touch (0 to 1)
 * brings out the attack. Move the pluck closer to the bridge for more bite.
 * Position is a fraction of the string length, strictly between 0 and 1.
 */
Func *fingerstyle_create(Func *frequency, Func *touch, Func *position)
{
    // The string starts a little sharp and settles into pitch.
    Func *start = add_(1, mul_(.018, touch));
    Func *pitch = decay_from(_(.045), start, ONE, frequency);
    Func *tone = damped_sine(pitch, _(1.25));

    // All harmonics follow the same pitch bend. Higher ones fade faster.
    for (int n = 2; n <= 9; n++)
    {
        Func *level = mul(touch, pluck_weight(n, position));
        Func *harmonic = damped_sine(mul_(n, pitch), _(1.25 / n));
        tone = add(tone, mul(level, harmonic));
    }

    return mul(touch, fade_in_(.003, distortion_(.32, tone)));
}

#endif // CSYNTH_FINGERSTYLE_H
