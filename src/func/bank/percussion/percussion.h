#ifndef CSYNTH_PERCUSSION_H
#define CSYNTH_PERCUSSION_H

#include "../../envelope/envelopes.h"
#include "../../filter/filters.h"
#include "../../gen/gens.h"
#include "./hihat.h"
#include "./kick_punch.h"
#include "./kick_soft.h"
#include "./ride.h"
#include "./rim.h"
#include "./snare/snare.h"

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

/** @brief A short, punchy kick. Touch ranges from 0 to 1. */
Func *kick_punch_touch(Func *touch) { return kick_punch_create(touch); }
Func *kick_punch_touch_(double touch) { return kick_punch_touch(_(touch)); }
Func *kick_punch(void) { return kick_punch_touch_(.7); }

/** @brief Closed and open hi-hats. A firmer strike brings out the high frequencies. */
Func *hihat_closed_touch(Func *touch) { return hihat_create(touch, _(.022)); }
Func *hihat_closed_touch_(double touch) { return hihat_closed_touch(_(touch)); }
Func *hihat_closed(void) { return hihat_closed_touch_(.7); }

Func *hihat_open_touch(Func *touch) { return hihat_create(touch, _(.135)); }
Func *hihat_open_touch_(double touch) { return hihat_open_touch(_(touch)); }
Func *hihat_open(void) { return hihat_open_touch_(.7); }

/** @brief A ride cymbal with a bright ping over a longer wash of noise. */
Func *ride_touch(Func *touch) { return ride_create(touch); }
Func *ride_touch_(double touch) { return ride_touch(_(touch)); }
Func *ride(void) { return ride_touch_(.7); }

/** @brief A rim hit with two short resonances and a noisy tail. */
Func *rim_touch(Func *touch) { return rim_create(touch); }
Func *rim_touch_(double touch) { return rim_touch(_(touch)); }
Func *rim(void) { return rim_touch_(.7); }

/** @brief Create a kick drum sound.  */
Func *bdrum(void)
{
    Func *freq = linear_env_(1, 60, 30);
    return damped_sine(freq, _(0.05));
}

/** @brief Create a hihat sound. */
Func *hihat(void)
{
    return decay_(0.05, hpf_(20000, mul_(0.5, white())));
}

#endif // CSYNTH_PERCUSSION_H
