#ifndef CSYNTH_PICK_H
#define CSYNTH_PICK_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../gen/const.h"

typedef struct
{
    double index;
    size_t selected;
} PickContext;

static double pick_eval(size_t count, Gen **args, Eval *eval, void *context_)
{
    PickContext *context = context_;
    double index = gen_eval(args[0], eval);
    // Held indices only need wrapping once per note.
    if (index != context->index)
    {
        if (!isfinite(index))
        {
            return 0;
        }
        double length = (double)(count - 1);
        double wrapped = fmod(floor(index), length);
        context->selected = (size_t)(wrapped < 0 ? wrapped + length : wrapped);
        context->index = index;
    }
    return gen_eval(args[1 + context->selected], eval);
}

/** Read a zero-based index at audio rate. Round down and wrap in either
 * direction. Only the selected input advances. Others resume where they left off. */
Func *pick_create(Func *index, size_t count, Func **inputs)
{
    if (!count)
    {
        return const_create(0);
    }
    if (!inputs || count >= SIZE_MAX / sizeof(*inputs))
    {
        return error_null_message(csErrorInvalidArgument, "Invalid input array for pick");
    }
    Func *output = func_create_args(NULL, pick_eval, NULL, NULL, sizeof(PickContext), NULL, FuncFlagNone, count + 1, NULL, "index, input");
    if (output)
    {
        output->args[0] = index;
        memcpy(output->args + 1, inputs, count * sizeof(*inputs));
    }
    return output;
}

#endif // CSYNTH_PICK_H
