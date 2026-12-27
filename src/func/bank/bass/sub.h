#ifndef CSYNTH_SUB_H
#define CSYNTH_SUB_H

#include "../../effect/distortion.h"
#include "../../envelope/envelopes.h"
#include "../../filter/filters.h"
#include "../../gen/gens.h"

/**
 * @brief Sub-bass with a kick-like attack. Start with a pure sine at zero
 * color and raise it to bring out the upper harmonics and saturation.
 */
Func *sub_bass_create(Func *frequency, Func *color)
{
    // The attack drops into the note. All three harmonics follow the same glide.
    Func *pitch = add(frequency, decay_from_env_(.021, 112, 0));
    Func *upper = add(mul_(.4, sine(mul_(2, pitch))), mul_(.23, sine(mul_(3, pitch))));
    Func *wave = add(sine(pitch), mul(color, upper));
    Func *tone = distortion(mul_(.6, color), wave);
    return fade_in_(.001, decay_(.76, tone));
}

#endif // CSYNTH_SUB_H
