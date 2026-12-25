#ifndef CSYNTH_KEY_H
#define CSYNTH_KEY_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../event/control_event.h"

/** @see key_create */
typedef struct
{
    /** @brief Super struct, allowing use of control_event_free. */
    ControlEventContext parent;
    /** @brief Key to trigger. */
    ControlEventKey key;
    /** @brief Normalized velocity of the held note. */
    double velocity;
    /** @brief Flag to indicate function reset. */
    bool reset;
} KeyContext;

static double key_eval(__U size_t count, __U Gen **args, Eval *eval, void *context_)
{
    KeyContext *context = (KeyContext *)context_;
    if (context->reset)
    {
        gen_reset(args[0]);
        context->reset = false;
    }
    if (!context->velocity)
    {
        return 0;
    }
    if (!eval)
    {
        Eval local = {.compute_flag = true, .params = {[EvalParamVelocity] = context->velocity}};
        return gen_eval(args[0], &local);
    }
    double restore = eval->params[EvalParamVelocity];
    eval->params[EvalParamVelocity] = context->velocity;
    double input = gen_eval(args[0], eval);
    eval->params[EvalParamVelocity] = restore;
    return input;
}

static void key_handle_event(ControlEvent *event, void *context_)
{
    KeyContext *context = (KeyContext *)context_;
    if (event->key.type == ControlEventTypeAllNotesOff)
    {
        context->velocity = 0;
        context->reset = false;
    }
    else if (control_event_key_equal(event->key, context->key))
    {
        context->velocity = event->key.midi.type == MidiTypeNoteOn ? (double)event->key.midi.data2 / 127 : 0;
        context->reset = context->velocity != 0;
    }
}

static csError key_init(__U size_t count, __U Gen **args, void *context_)
{
    KeyContext *context = (KeyContext *)context_;
    return control_event_add(&context->parent);
}

/**
 * @brief Gate a voice and expose its velocity through EvalParamVelocity.
 * The voice chooses how to respond to velocity.
 *
 * @param channel The MIDI channel.
 * @param pitch The MIDI key pitch.
 * @param input The input function to sample after trigger.
 * @return Func* Key function.
 */
Func *key_create(int channel, int pitch, Func *input)
{
    KeyContext initial = {
        .parent = {.handle_event = key_handle_event},
        .key = {
            .type = ControlEventTypeMidi,
            .midi = {
                .type = MidiTypeNoteOff,
                .channel = channel - 1,
                .data1 = pitch,
            }},
    };
    return func_create(key_init, key_eval, control_event_free, NULL, sizeof(KeyContext), &initial, FuncFlagNone, input);
}

#endif // CSYNTH_KEY_H
