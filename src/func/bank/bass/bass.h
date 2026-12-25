#ifndef CSYNTH_BASS_H
#define CSYNTH_BASS_H

#include "./fingerstyle.h"
#include "./reese.h"
#include "./sub.h"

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

/** @brief Play a sustained Reese bass with a moving or fixed filter cutoff in Hz. */
Func *bass_reese(Func *frequency, Func *cutoff) { return reese_create(frequency, cutoff); }
Func *bass_reese_(Func *frequency, double cutoff) { return bass_reese(frequency, _(cutoff)); }

/** @brief Play a sub-bass note with variable harmonic color. */
Func *bass_sub_color(Func *frequency, Func *color)
{
    return sub_bass_create(frequency, color);
}

/** @brief Play a sub-bass note with fixed color. Try 0 for a pure sine. */
Func *bass_sub_color_(Func *frequency, double color)
{
    return bass_sub_color(frequency, _(color));
}

/** @brief Play a sub-bass note with a little saturation. */
Func *bass_sub(Func *frequency)
{
    return bass_sub_color_(frequency, .72);
}

#endif // CSYNTH_BASS_H
