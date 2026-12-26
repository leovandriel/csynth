#ifndef CSYNTH_ACCENTS_H
#define CSYNTH_ACCENTS_H

#include "../gen/const.h"
#include "./seq.h"

typedef Func *(*accents_voice)(Func *touch);

/**
 * Build a monophonic pattern. Digits 1–9 strike the voice with touch
 * 1/9 through 1. A space lets the last hit ring until the next strike.
 * The clock advances in steps per sample.
 */
Func *accents_create(const char *steps, Func *tick, accents_voice voice)
{
    if (!steps || !tick || !voice)
    {
        return error_null(csErrorInvalidArgument);
    }
    size_t hits = 0;
    for (const char *p = steps; *p; p++)
    {
        if (*p == ' ')
        {
            continue;
        }
        if (*p < '1' || *p > '9')
        {
            return error_null_message(csErrorInvalidArgument, "Invalid accent '%c' at step %td, use 1-9 or a space", *p, p - steps + 1);
        }
        hits++;
    }
    if (hits > (SIZE_MAX / sizeof(Func *) - 1) / 2)
    {
        return error_null(csErrorInvalidArgument);
    }
    Func **args = malloc_((2 * hits + 1) * sizeof(*args));
    if (!args)
    {
        return error_null(csErrorMemoryAlloc);
    }
    size_t count = 0;
    args[count++] = tick;
    for (size_t i = 0; steps[i]; i++)
    {
        if (steps[i] != ' ')
        {
            Func *offset = const_create((double)i);
            Func *touch = const_create((steps[i] - '0') / 9.0);
            Func *sound = touch ? voice(touch) : NULL;
            if (!offset || !sound)
            {
                free_(args);
                return NULL;
            }
            args[count++] = offset;
            args[count++] = sound;
        }
    }
    Func *output = seq_abs_create(count, args);
    free_(args);
    return output;
}

#endif // CSYNTH_ACCENTS_H
