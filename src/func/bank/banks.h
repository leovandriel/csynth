#ifndef CSYNTH_BANKS_H
#define CSYNTH_BANKS_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../effect/effects.h"
#include "../filter/envelopes.h"
#include "../filter/filters.h"
#include "../gen/gens.h"
#include "../gen/sine.h"
#include "./bass/fingerstyle.h"
#include "./piano.h"
#include "./strings/pluck.h"

/** @brief Play a finger-plucked bass with variable touch and plucking position. */
Func *bass_fingerstyle_at(Func *frequency, Func *touch, Func *position)
{
    return fingerstyle_create(frequency, touch, position);
}

/** @brief Play with a fixed touch and plucking position. */
Func *bass_fingerstyle_at_(Func *frequency, double touch, double position)
{
    return bass_fingerstyle_at(frequency, _(touch), _(position));
}

/** @brief Play a mellow note about a third of the way from the bridge. */
Func *bass_fingerstyle(Func *frequency)
{
    return bass_fingerstyle_at_(frequency, .7, .34);
}

/** @brief Create a kick drum sound.  */
Func *bdrum(void)
{
    Func *freq = linear_env_(1, 60, 30);
    return decay_(0.05, sine(freq));
}

/** @brief Create a hihat sound. */
Func *hihat(void)
{
    return decay_(0.05, hpf_(20000, mul_(0.5, white())));
}

/** @brief Create a snare drum sound. */
Func *snare(void)
{
    return decay_(0.05, mul_(0.25, white()));
}

Func *boards(Func *frequency)
{
    return detune_(.005, sine_(.03), triangle(frequency));
}

#endif // CSYNTH_BANKS_H
