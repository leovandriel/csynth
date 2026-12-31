#ifndef CSYNTH_KEYBOARD_INPUT_H
#define CSYNTH_KEYBOARD_INPUT_H

#include <string.h>

#include "./control_queue.h"
#include "./keyboard_state.h"

static void keyboard_input_press(const ControlMessage *message)
{
    keyboard_state_press(message->target, message->key);
}

static inline bool keyboard_input_send(Keys *keys, int key)
{
    if (!keys || (unsigned)key >= KEYBOARD_KEY_COUNT)
    {
        return false;
    }
    return control_queue_send((ControlMessage){.target = keys, .apply = keyboard_input_press, .key = key}, false);
}

static void keyboard_input_set(const ControlMessage *message)
{
    Keys *keys = message->target;
    keys->down[message->key] = message->value;
    if (message->value)
    {
        keyboard_state_press(keys, message->key);
    }
}

static inline bool keyboard_input_hold(Keys *keys, unsigned key, bool down)
{
    return keys && key < KEYBOARD_KEY_COUNT && control_queue_send((ControlMessage){.target = keys, .apply = keyboard_input_set, .key = key, .value = down}, false);
}

static void keyboard_input_clear(const ControlMessage *message)
{
    Keys *keys = message->target;
    memset(keys->down, 0, sizeof(keys->down));
}

static inline void keyboard_input_release(Keys *keys)
{
    control_queue_send((ControlMessage){.target = keys, .apply = keyboard_input_clear}, true);
}

#endif // CSYNTH_KEYBOARD_INPUT_H
