#ifndef CSYNTH_MIDI_VALUE_H
#define CSYNTH_MIDI_VALUE_H

#include <float.h>
#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../event/midi_state.h"
#include "../../util/math.h"

/** @see midi_value_create */
typedef struct
{
    /** @brief MIDI type to get value for. */
    MidiType type;
    /** @brief MIDI channel to get value for. */
    uint8_t channel;
    /** @brief MIDI control number to get value for. */
    uint8_t data1;
} MidiValueContext;

static double midi_value_eval(__U size_t count, __U Gen **args, __U Eval *eval, void *context_)
{
    MidiValueContext *context = (MidiValueContext *)context_;
    return midi_state_get(context->type, context->channel, context->data1);
}

/**
 * @brief Create a function that gets a MIDI control value.
 *
 * @param type MIDI message type.
 * @param channel MIDI channel.
 * @param control MIDI control number.
 * @return Func* Value function.
 */
Func *midi_value_create(MidiType type, int channel, int control)
{
    MidiValueContext initial = {
        .type = type,
        .channel = channel - 1,
        .data1 = control,
    };
    return func_create(NULL, midi_value_eval, NULL, NULL, sizeof(MidiValueContext), &initial, FuncFlagSkipReset);
}

typedef struct
{
    double position;
    double start, end;
    double target, output;
    double rate;
} MidiValueExContext;

static double midi_value_ex_eval(__U size_t count, Gen **args, Eval *eval, void *context_)
{
    MidiValueExContext *context = context_;
    double position = gen_eval(args[0], eval);
    double start = gen_eval(args[1], eval);
    double end = gen_eval(args[2], eval);
    if (context->position < 0)
    {
        context->output = start;
    }

    // React to a new MIDI value immediately. Sample moving bounds on compute ticks.
    bool update_range = (!eval || eval->compute_flag) && (start != context->start || end != context->end);
    if (position != context->position || update_range)
    {
        context->position = position;
        context->start = start;
        context->end = end;
        context->target = start * pow(end / start, position);
    }

    // Slew in output units so a full turn takes the same time in either direction.
    double output = context->target;
    if (context->rate && eval && context->start != context->end)
    {
        double step = fabs(context->end - context->start) * context->rate * eval->wall_tick;
        output = math_clamp(output, context->output - step, context->output + step);
    }
    context->output = output;
    return output;
}

/** Map raw MIDI positions exponentially, then smooth the output in wall time. */
Func *midi_value_ex_create(int channel, int control, Func *start, Func *end, double seconds)
{
    MidiValueExContext initial = {.position = -1, .rate = seconds > 0 ? 1 / seconds : 0};
    Func *position = midi_value_create(MidiTypeController, channel, control);
    return func_create(NULL, midi_value_ex_eval, NULL, NULL, sizeof(initial), &initial, FuncFlagNone, position, start, end);
}

#endif // CSYNTH_MIDI_VALUE_H
