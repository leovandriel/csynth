#ifndef CSYNTH_MIX_H
#define CSYNTH_MIX_H

#include "../effect/delay.h"
#include "../op/ops.h"

/** Mix offset, sound pairs. Each sound starts on its own clock and keeps
 * ringing when the next one starts. Offsets follow delay's timing rules. */
Func *mix_abs_create(Func *tick, size_t count, Func **args)
{
    if (count % 2 || (count && !args))
    {
        return error_null_message(csErrorInvalidArgument, "mix_abs needs an input after each offset");
    }
    Func *mix = add_create(count / 2, NULL);
    if (mix)
    {
        for (size_t i = 0; i < count; i += 2)
        {
            mix->args[i / 2] = delay_duration_create(tick, args[i], args[i + 1]);
        }
    }
    return mix;
}

/** Start the first sound immediately, then space the others one interval apart.
 * As with delay, changing the interval affects only sounds still waiting. */
Func *mix_fix_create(Func *tick, Func *interval, size_t count, Func **inputs)
{
    if (count && !inputs)
    {
        return error_null(csErrorInvalidArgument);
    }
    Func *mix = add_create(count, inputs);
    if (mix)
    {
        for (size_t i = 1; i < count; i++)
        {
            Func *offset = mul_((double)i, interval);
            mix->args[i] = delay_duration_create(tick, offset, inputs[i]);
        }
    }
    return mix;
}

#endif // CSYNTH_MIX_H
