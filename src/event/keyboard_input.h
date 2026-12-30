#ifndef CSYNTH_KEYBOARD_INPUT_H
#define CSYNTH_KEYBOARD_INPUT_H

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

#endif // CSYNTH_KEYBOARD_INPUT_H
