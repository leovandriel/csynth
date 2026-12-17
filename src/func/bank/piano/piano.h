#ifndef CSYNTH_PIANO_H
#define CSYNTH_PIANO_H

#include "./electric.h"

/** @brief Play an electric piano note with variable touch. */
Func *piano_electric_touch(Func *frequency, Func *touch)
{
    return electric_create(frequency, touch);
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
