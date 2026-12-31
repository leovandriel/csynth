#ifndef CSYNTH_ACTUATE_H
#define CSYNTH_ACTUATE_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../event/keyboard_state.h"

typedef struct
{
    Keys *keys;
    int key;
    bool completed;
} ActuateContext;

// TODO(leo): Revisit press timing with replay. Each generator presses separately,
// and only readers evaluated afterward see the press on this sample.
static double actuate_eval(CS_UNUSED size_t count, CS_UNUSED Gen **args, CS_UNUSED Eval *eval, void *context)
{
    ActuateContext *press = context;
    if (!press->completed)
    {
        keyboard_state_press(press->keys, press->key);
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
