#ifndef CSYNTH_STRING_WAVEGUIDE_H
#define CSYNTH_STRING_WAVEGUIDE_H

#include "../../gen/param.h"
#include "../../gen/waveguide.h"

/** An electric string. Blend the displacement and velocity at the pickup. */
Func *string_waveguide(Func *frequency, double position, Func *pickup)
{
    Waveguide string = {
        .loss = .64,
        .damping = .086 * 440,
        .displacement = 2.05 * .29,
        .velocity = 2.05 * .48,
        .spacing = .014,
    };
    waveguide_excite(&string, position, 1);
    return waveguide_create(frequency, param(EvalParamPitchTick), pickup, &string);
}

#endif // CSYNTH_STRING_WAVEGUIDE_H
