#ifndef CSYNTH_MIDI_VALUE_H
#define CSYNTH_MIDI_VALUE_H

#include <float.h>
#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../event/midi_state.h"
#include "../../util/math.h"
#include "../gen/field.h"

/** Read the normalized position of a MIDI controller. */
Func *midi_value_create(Midi *midi, unsigned number)
{
    if (!midi || number >= MIDI_NOTE_COUNT)
    {
        return error_null(csErrorInvalidArgument);
    }
    return field(&midi->cc[number]);
}

typedef struct
{
    double position;
    double start, end;
    double target, output;
    double rate;
} MidiValueExContext;

static double midi_value_ex_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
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
Func *midi_value_ex_create(Func *position, Func *start, Func *end, double seconds)
{
    MidiValueExContext initial = {.position = -1, .rate = seconds > 0 ? 1 / seconds : 0};
    return func_create(NULL, midi_value_ex_eval, NULL, NULL, sizeof(initial), &initial, FuncFlagNone, position, start, end);
}

#endif // CSYNTH_MIDI_VALUE_H
