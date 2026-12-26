#ifndef CSYNTH_SEQ_H
#define CSYNTH_SEQ_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../gen/const.h"

/** @see seq_create */
typedef struct
{
    /** @brief Total elapsed. */
    double time;
    /** @brief Index of the current function. */
    size_t index;
} SeqContext;

static double seq_eval_abs(size_t count, Gen **args, Eval *eval, void *context_)
{
    SeqContext *context = (SeqContext *)context_;
    double tick = gen_eval(args[0], eval);
    double output = 0.0;
    // TODO(leo): use context->index and track time per interval (allowing
    // variable durations)
    for (size_t index = count / 2; index > 0; index--)
    {
        double offset = gen_eval(args[index * 2 - 1], eval);
        if (context->time >= offset)
        {
            output = gen_eval(args[index * 2], eval);
            break;
        }
    }
    context->time += tick;
    return output;
}

/**
 * @brief Sequential composition of functions.
 *
 * Takes multiple time-input pairs (both functions) and composes these
 * sequentially, each input starting a given time.
 *
 * @param count One tick followed by pairs of offset, input.
 * @param args Array of function arguments
 * @return Func* Sequence function.
 */
Func *seq_abs_create(size_t count, Func **args)
{
    if (count % 2 == 0)
    {
        return error_null_message(csErrorInvalidArgument, "seq_abs needs an input after each offset");
    }
    return func_create_args(NULL, seq_eval_abs, NULL, NULL, sizeof(SeqContext), NULL, FuncFlagNone, count, args, "tick, input");
}

static double seq_eval_rel(size_t count, Gen **args, Eval *eval, void *context_)
{
    SeqContext *context = (SeqContext *)context_;
    double tick = gen_eval(args[0], eval);
    double offset = 0.0;
    double output = 0.0;
    // TODO(leo): use context->index and track time per interval (allowing
    // variable durations)
    for (size_t index = 0; index < count / 2; index++)
    {
        offset += gen_eval(args[index * 2 + 2], eval);
        if (context->time < offset)
        {
            output = gen_eval(args[index * 2 + 1], eval);
            break;
        }
    }
    context->time += tick;
    return output;
}

/**
 * @brief Sequential composition of functions.
 *
 * Takes multiple input-duration pairs (both functions) and composes these
 * sequentially, each input having given duration.
 *
 * @param count One tick followed by pairs of input, duration.
 * @param args Array of function arguments
 * @return Func* Sequence function.
 */
Func *seq_rel_create(size_t count, Func **args)
{
    if (count % 2 == 0)
    {
        return error_null_message(csErrorInvalidArgument, "seq_rel needs a duration after each input");
    }
    return func_create_args(NULL, seq_eval_rel, NULL, NULL, sizeof(SeqContext), NULL, FuncFlagNone, count, args, "tick, input");
}

typedef struct
{
    size_t index;
    double quiet;
    double threshold;
    size_t frames; // Zero selects the tick input.
} SeqSilenceContext;

static double seq_eval_seq(size_t count, Gen **args, Eval *eval, void *context_)
{
    SeqSilenceContext *context = context_;
    double tick = context->frames ? 1 : gen_eval(args[0], eval);
    double output = gen_eval(args[context->index], eval);
    if (context->index + 1 < count)
    {
        context->quiet = fabs(output) < context->threshold ? context->quiet + tick : 0;
        if (context->quiet >= (context->frames ? (double)context->frames : 1))
        {
            context->index++;
            context->quiet = 0;
        }
    }
    return output;
}

/** First argument is the fraction of the required quiet period per sample.
 * Advance after one uninterrupted period below the amplitude threshold. */
Func *seq_silence_create(double threshold, size_t count, Func **args)
{
    if (count == 1)
    {
        return const_create(0);
    }
    if (!count || !args || !args[0] || !(threshold > 0))
    {
        return error_null(csErrorInvalidArgument);
    }
    SeqSilenceContext initial = {.index = 1, .threshold = threshold};
    return func_create_args(NULL, seq_eval_seq, NULL, NULL, sizeof(initial), &initial, FuncFlagNone, count, args, "tick, input");
}

/** Advance after a fixed number of quiet samples, even without an Eval. */
Func *seq_silence_frames_create(size_t frames, double threshold, size_t count, Func **args)
{
    if (!count)
    {
        return const_create(0);
    }
    if (!frames || !(threshold > 0) || !args)
    {
        return error_null(csErrorInvalidArgument);
    }
    SeqSilenceContext initial = {.threshold = threshold, .frames = frames};
    return func_create_args(NULL, seq_eval_seq, NULL, NULL, sizeof(initial), &initial, FuncFlagNone, count, args, "input");
}

/** Original sample-count shorthand. */
Func *seq_seq_create(size_t count, Func **args) { return seq_silence_frames_create(10, .001, count, args); }

static double seq_eval_fix(size_t count, Gen **args, Eval *eval, void *context_)
{
    SeqContext *context = (SeqContext *)context_;
    double tick = gen_eval(args[0], eval);
    double position = context->time;
    context->time += tick;
    return position >= 0 && position < (double)(count - 1) ? gen_eval(args[1 + (size_t)position], eval) : 0;
}

/**
 * @brief Sequential composition of functions.
 *
 * Takes periods-per-sample (tick) and multiple input functions and composes
 * these sequentially, each sampled for a fixed duration.
 *
 * @param count One tick followed by any number of inputs.
 * @param args Array of function arguments
 * @return Func* Seq function
 */
Func *seq_fix_create(size_t count, Func **args)
{
    if (!count)
    {
        return error_null_message(csErrorInvalidArgument, "seq_fix needs a tick");
    }
    return func_create_args(NULL, seq_eval_fix, NULL, NULL, sizeof(SeqContext), NULL, FuncFlagNone, count, args, "tick, input");
}

#endif // CSYNTH_SEQ_H
