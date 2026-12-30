#ifndef CSYNTH_KEYS_H
#define CSYNTH_KEYS_H

#include "../../event/keyboard_state.h"
#include "../gen/field.h"
#include "../time/times.h"

static const char KEYBOARD_KEYS[] = "zsxdcvgbhnjm,l.;/";

/** Count key presses, including repeated presses of the same key. */
Func *presses(Keys *keys, unsigned key)
{
    if (!keys || key >= ARRAY_SIZE(keys->presses))
    {
        return error_null(csErrorInvalidArgument);
    }
    return field(&keys->presses[key]);
}

/** Retrigger when the press count changes. Remember the last count across resets. */
Func *tap(Keys *keys, unsigned key, Func *input)
{
    return restart(continuous(changed(presses(keys, key))), input);
}

/** Play a chromatic row starting at the written pitch on z. */
Func *typing(Keys *keys, Func *input)
{
    if (!keys || !input)
    {
        return error_null(csErrorInvalidArgument);
    }
    Func *mix = add_create(strlen(KEYBOARD_KEYS), NULL);
    if (mix)
    {
        for (size_t i = 0; i < mix->count; i++)
        {
            mix->args[i] = tap(keys, KEYBOARD_KEYS[i], pitch_(exp2(i / 12.), input));
        }
    }
    return mix;
}

#endif // CSYNTH_KEYS_H
