#ifndef CSYNTH_KEYBOARD_STATE_H
#define CSYNTH_KEYBOARD_STATE_H

#define KEYBOARD_KEY_COUNT 128

/** Zero-initialize one caller-owned set of ASCII key counts. */
typedef struct
{
    double presses[KEYBOARD_KEY_COUNT];
} Keys;

static inline void keyboard_state_press(Keys *keys, unsigned key)
{
    if (key < KEYBOARD_KEY_COUNT)
    {
        keys->presses[key]++;
    }
}

#endif // CSYNTH_KEYBOARD_STATE_H
