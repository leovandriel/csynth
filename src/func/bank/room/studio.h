#ifndef CSYNTH_STUDIO_H
#define CSYNTH_STUDIO_H

#include "../../effect/delay.h"
#include "../../filter/lpf.h"
#include "../../gen/impulse.h"
#include "../../gen/uniform.h"
#include "../../op/ops.h"

static Func *studio_reflection(Func *tick, double seconds, double gain)
{
    return delay_create(dvd_(tick, seconds), mul_(gain, impulse_create()));
}

static Func *studio_tail(Func *tick, size_t seed)
{
    // As the echoes overlap, the high frequencies die away first.
    Func *time = sum(tick);
    Func *cutoff = mul_(5700, decay_op_(.33, time));
    Func *noise = lpf_create(mul(tick, cutoff), uniform_seed_create(seed));
    Func *attack = sub(_(1), decay_op_(.0125, time));
    Func *decay = decay_op_(.2, time);
    return mul(attack, decay, noise);
}

/** @brief Half a second of synthetic studio response. Tick is in seconds per sample. */
Func *studio_create(Func *tick, bool right, size_t seed)
{
    // Times in seconds preserve the original reflection positions at 44.1 kHz.
    Func *first = studio_reflection(tick, right ? .01403 : .01113, .18);
    Func *second = studio_reflection(tick, right ? .02312 : .02639, -.14);
    Func *third = studio_reflection(tick, right ? .03968 : .03469, .11);

    Func *tail = delay_create(dvd_(tick, .02605), studio_tail(tick, seed + right));
    Func *fade = smooth_op_(.5, .45, sum(tick));
    return add(impulse_create(), first, second, third, mul(_(.013), fade, tail));
}

#endif // CSYNTH_STUDIO_H
