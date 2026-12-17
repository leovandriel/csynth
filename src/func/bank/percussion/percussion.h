#ifndef CSYNTH_PERCUSSION_H
#define CSYNTH_PERCUSSION_H

#include "../../filter/envelopes.h"
#include "../../filter/filters.h"
#include "../../gen/gens.h"
#include "./kick_soft.h"

/** @brief Play a soft kick with variable touch. */
Func *kick_soft_touch(Func *touch)
{
    return kick_soft_create(touch);
}

/** @brief Play a soft kick with fixed touch. */
Func *kick_soft_touch_(double touch)
{
    return kick_soft_touch(_(touch));
}

/** @brief Play a soft kick with medium touch. */
Func *kick_soft(void)
{
    return kick_soft_touch_(.7);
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

#endif // CSYNTH_PERCUSSION_H
