#ifndef CSYNTH_WRAP_H
#define CSYNTH_WRAP_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../time/times.h"

typedef double (*wrap_callback)(double input, void *context);

/** @see wrap_create */
typedef struct
{
    /** @brief Evaluation callback, invoked by the generator. */
    wrap_callback callback;
    /** @brief Callback context. */
    void *context;
} WrapContext;

static double wrap_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    WrapContext *context = (WrapContext *)context_;
    double input = gen_eval(args[0], eval);
    return context->callback(input, context->context);
}

/**
 * @brief Create a function that wraps a C function.
 *
 * This is a simplified version of `func_create` that only takes a single input.
 *
 * @param callback The callback function that maps the input sample to output.
 * @param input Input signal.
 * @param context Callback context.
 * @return Func* Wrap function.
 */
Func *wrap_create(wrap_callback callback, Func *input, void *context)
{
    WrapContext initial = {
        .callback = callback,
        .context = context,
    };
    return func_create(NULL, wrap_eval, NULL, NULL, sizeof(WrapContext), &initial, FuncFlagNone, input);
}

/** @brief Shorthand for `wrap_create`. */
Func *wrap(wrap_callback callback, Func *input, void *context) { return wrap_create(callback, input, context); }
/** @brief Shorthand for `wrap_create`, using an EvalParamPitchTick timer. */
Func *wrap_(wrap_callback callback, void *context) { return wrap(callback, timer(EvalParamPitchTick), context); }

#endif // CSYNTH_WRAP_H
