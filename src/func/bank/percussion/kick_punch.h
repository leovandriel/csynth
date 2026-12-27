#ifndef CSYNTH_KICK_PUNCH_H
#define CSYNTH_KICK_PUNCH_H

#include "../../effect/distortion.h"
#include "../../envelope/envelopes.h"
#include "../../filter/filters.h"

/** A short drum with a pitched beater and a low, quickly damped head. */
Func *kick_punch_create(Func *touch)
{
    Func *drop = mul(add_(94, mul_(78, touch)), smooth_env_(.032, 0));
    Func *head = sine(add_(54, drop));
    Func *body = rounded_(0, .001, .16, .24, decay_(.066, head));
    Func *beater = noise_band_(2750, .95);
    Func *click = mul(touch, smooth_(.012, 0, beater));
    return mul(touch, distortion_(.75, add(body, mul_(.38, click))));
}

#endif // CSYNTH_KICK_PUNCH_H
