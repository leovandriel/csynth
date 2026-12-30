#ifndef CSYNTH_KEYBOARD_INPUT_H
#define CSYNTH_KEYBOARD_INPUT_H

#include "./control_queue.h"
#include "./keyboard_state.h"

static void keyboard_input_press(ControlEvent *event, void *target)
{
    keyboard_state_press(target, event->key.keyboard);
}

bool keyboard_input_send(Keys *keys, double time, int key)
{
    if (!keys || (unsigned)key >= sizeof(keys->presses) / sizeof(*keys->presses))
    {
        return false;
    }
    ControlEvent event = {.time = time, .key = {.type = ControlEventTypeKeyboard, .keyboard = key}};
    return control_queue_send((ControlMessage){event, keyboard_input_press, keys}, false);
}

#endif // CSYNTH_KEYBOARD_INPUT_H
