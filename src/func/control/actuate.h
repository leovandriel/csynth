#ifndef CSYNTH_ACTUATE_H
#define CSYNTH_ACTUATE_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../event/control_event.h"
#include "../../event/keyboard_state.h"

typedef struct
{
    Keys *keys;
    int key;
    bool completed;
} ActuateContext;

static double actuate_eval(__U size_t count, __U Gen **args, Eval *eval, void *context)
{
    ActuateContext *press = context;
    if (!press->completed)
    {
        keyboard_state_press(press->keys, press->key);
        control_event_broadcast_keyboard(eval ? eval->wall_time : 0, press->key);
        press->completed = true;
    }
    return 0;
}

/** Press once on the first sample and again after each reset. */
Func *actuate_create(Keys *keys, int key)
{
    if (!keys)
    {
        return error_null(csErrorInvalidArgument);
    }
    ActuateContext initial = {.keys = keys, .key = key};
    return func_create(NULL, actuate_eval, NULL, NULL, sizeof(initial), &initial, FuncFlagNone);
}

#endif // CSYNTH_ACTUATE_H
