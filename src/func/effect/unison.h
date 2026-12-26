#ifndef CSYNTH_UNISON_H
#define CSYNTH_UNISON_H

#include "../op/ops.h"

/**
 * @brief Create a function that generates unison by averaging copies of input
 * function.
 *
 * This is usually combined with detune to create a unison effect.
 *
 * @param count Number of signals.
 * @param input Input signal to be duplicated.
 * @return Func* Unison function.
 */
Func *unison_create(size_t count, Func *input)
{
    Func *voices = add_create(count, NULL);
    if (voices)
    {
        for (size_t i = 0; i < count; i++)
        {
            voices->args[i] = input;
        }
    }
    return avg_sum(voices);
}

#endif // CSYNTH_UNISON_H
