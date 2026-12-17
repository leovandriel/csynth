#ifndef CSYNTH_PERCUSSION_H
#define CSYNTH_PERCUSSION_H

#include "../../filter/envelopes.h"
#include "../../filter/filters.h"
#include "../../gen/gens.h"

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
