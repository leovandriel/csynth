#ifndef CSYNTH_BASS_H
#define CSYNTH_BASS_H

#include "./fingerstyle.h"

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

#endif // CSYNTH_BASS_H
