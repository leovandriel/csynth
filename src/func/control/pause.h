#ifndef CSYNTH_PAUSE_H
#define CSYNTH_PAUSE_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../event/control_event.h"

/** @see pause_create */
typedef struct
{
    /** @brief Super struct, allowing use of control_event_free. */
    ControlEventContext parent;
    /** @brief Key to pause/play. */
    ControlEventKey key;
    /** @brief Flag to indicate if paused. */
    bool paused;
    /** @brief Flag to reset function. */
    bool reset;
    /** @brief Flag to configure resetting on/off. */
    bool play_reset;
} PauseContext;

static void pause_reset_state(void *context, const void *initial)
{
    PauseContext *pause = context;
    pause->paused = ((const PauseContext *)initial)->paused;
    pause->reset = false;
}

static double pause_eval(__U size_t count, __U Gen **args, Eval *eval, void *context_)
{
    PauseContext *context = (PauseContext *)context_;
    if (context->reset)
    {
        gen_reset(args[0]);
        context->reset = false;
    }
    return context->paused ? 0 : gen_eval(args[0], eval);
}

static void pause_handle_event(ControlEvent *event, void *context_)
{
    PauseContext *context = (PauseContext *)context_;
    if (control_event_key_equal(event->key, context->key))
    {
        context->paused = !context->paused;
        context->reset = context->play_reset;
    }
}

/**
 * @brief Create function to pause/unpause based on key stroke.
 *
 * @param key Key index to listen for.
 * @param play_reset Reset input on play.
 * @param paused Initial pause state.
 * @param input Input function to pause/unpause.
 * @return Func* Pause function.
 */
Func *pause_create(int key, bool play_reset, bool paused, Func *input)
{
    PauseContext initial = {
        .parent = {.handle_event = pause_handle_event},
        .key = {
            .type = ControlEventTypeKeyboard,
            .keyboard = key,
        },
        .play_reset = play_reset,
        .paused = paused,
    };
    Func *f = func_create(control_event_init, pause_eval, control_event_free, NULL, sizeof(PauseContext), &initial, FuncFlagNone, input);
    return func_with_reset(f, pause_reset_state);
}

#endif // CSYNTH_PAUSE_H
