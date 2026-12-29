#ifndef CSYNTH_KEYBOARD_STATE_H
#define CSYNTH_KEYBOARD_STATE_H

/** Zero-initialize one caller-owned set of ASCII key counts. */
typedef struct
{
    double presses[128];
} Keys;

static inline void keyboard_state_press(Keys *keys, unsigned key)
{
    if (key < sizeof(keys->presses) / sizeof(*keys->presses))
    {
        keys->presses[key]++;
    }
}

#endif // CSYNTH_KEYBOARD_STATE_H
