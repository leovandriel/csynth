#ifndef CSYNTH_GEN_H
#define CSYNTH_GEN_H

#include <math.h>
#include <string.h>

#include "../mem/alloc.h"
#include "../util/error.h"
#include "./def.h"

static void gen_dispose(Gen *gen, bool initialized)
{
    Func *func = gen->func;
    if (initialized && func->free_cb)
    {
        func->free_cb(gen->count, gen->context);
    }
    for (size_t i = 0; i < gen->count; i++)
    {
        if (gen->args[i])
        {
            gen_dispose(gen->args[i], true);
        }
    }
    free_(gen->args);
    if (!(func->flags & FuncFlagShared))
    {
        free_(gen->context);
    }
    if (func->init_cb)
    {
        free_(gen->reset);
    }
    free_(gen);
}

void gen_free(Gen *gen)
{
    gen_dispose(gen, true);
}

// A source is a generator tree evaluated once per frame. Outputs and
// share() use the same list. Only explicit shares reuse a source.
typedef struct Source
{
    Func *func;
    Gen *gen;
    double value;
    struct Source *next;
} Source;

typedef struct
{
    Source *first;
    Source *last;
} SourceList;

static Gen *gen_build(Func *func, SourceList *sources);

static Source *gen_source(Func *func, SourceList *sources)
{
    if (!sources)
    {
        return error_null_message(csErrorInit, "share requires a sampler and cannot run inside a read-ahead function");
    }
    Func *input = func;
    if (func && (func->flags & FuncFlagShared))
    {
        for (Source *source = sources->first; source; source = source->next)
        {
            if (source->func == func)
            {
                return source;
            }
        }
        input = func->args[0];
    }
    Gen *gen = gen_build(input, sources);
    if (!gen)
    {
        return NULL;
    }
    Source *source = malloc_(sizeof(Source));
    if (!source)
    {
        gen_free(gen);
        return error_null(csErrorMemoryAlloc);
    }
    *source = (Source){.func = func, .gen = gen};

    // Append after building the input so its dependencies run first.
    if (sources->last)
    {
        sources->last->next = source;
    }
    else
    {
        sources->first = source;
    }
    sources->last = source;
    return source;
}

static Gen *gen_build(Func *func, SourceList *sources)
{
    if (!func)
    {
        return error_null_message(csErrorInvalidArgument, "Missing function");
    }
    Gen *gen = calloc_(1, sizeof(Gen));
    if (!gen)
    {
        return error_null(csErrorMemoryAlloc);
    }
    gen->func = func;
    if (func->flags & FuncFlagShared)
    {
        // This leaf borrows the source's current sample as its context.
        Source *source = gen_source(func, sources);
        if (!source)
        {
            free_(gen);
            return NULL;
        }
        gen->context = &source->value;
        return gen;
    }
    size_t count = func->count;
    if (count)
    {
        gen->args = calloc_(count, sizeof(Gen *));
        if (!gen->args)
        {
            free_(gen);
            return error_null(csErrorMemoryAlloc);
        }
        gen->count = count;
    }
    if (func->size)
    {
        gen->context = calloc_(1, func->size);
        if (!gen->context)
        {
            gen_dispose(gen, false);
            return error_null(csErrorMemoryAlloc);
        }
        if (func->initial)
        {
            memcpy(gen->context, func->initial, func->size);
        }
    }
    // Only the default reset needs a snapshot of the initialized context.
    init_callback init = func->init_cb;
    if (!init)
    {
        gen->reset = func->initial;
    }
    else if (func->size && !func->reset_cb && !(func->flags & FuncFlagSkipReset))
    {
        gen->reset = malloc_(func->size);
        if (!gen->reset)
        {
            gen_dispose(gen, false);
            return error_null(csErrorMemoryAlloc);
        }
    }
    if (func->flags & FuncFlagReadAhead)
    {
        sources = NULL;
    }
    for (size_t i = 0; i < count; i++)
    {
        gen->args[i] = gen_build(func->args[i], sources);
        if (!gen->args[i])
        {
            gen_dispose(gen, false);
            return NULL;
        }
    }
    if (init)
    {
        csError error = init(count, gen->args, gen->context);
        if (error)
        {
            gen_dispose(gen, false);
            return error_null_message(error, "Unable to initialize %s (%s)", func->name ? func->name : "unnamed function", error_message(error));
        }
        if (gen->reset)
        {
            memcpy(gen->reset, gen->context, func->size);
        }
    }
    return gen;
}

Gen *gen_create(Func *func)
{
    return gen_build(func, NULL);
}

double gen_eval(Gen *gen, Eval *eval)
{
    if (eval != NULL)
    {
        eval->gen_count++;
    }
    Func *func = gen->func;
    double output = func->eval_cb(gen->count, gen->args, eval, gen->context);
#ifdef GEN_DEBUG
    if (!isfinite(output))
    {
        error_catch_message(csErrorFiniteValue, "%s produced %g", func->name ? func->name : "Unnamed function", output);
    }
#endif
    return output;
}

void gen_reset(Gen *gen)
{
    Func *func = gen->func;
    if ((func->flags & FuncFlagStopReset) == 0)
    {
        for (size_t i = 0; i < gen->count; i++)
        {
            gen_reset(gen->args[i]);
        }
    }
    if ((func->flags & FuncFlagSkipReset) == 0)
    {
        if (func->reset_cb != NULL)
        {
            func->reset_cb(gen->context, func->initial);
        }
        else if (gen->context != NULL)
        {
            if (gen->reset != NULL)
            {
                memcpy(gen->context, gen->reset, func->size);
            }
            else
            {
                memset(gen->context, 0, func->size);
            }
        }
    }
}

size_t gen_count(Gen *gen)
{
    size_t sum = 1;
    for (size_t i = 0; i < gen->count; i++)
    {
        sum += gen_count(gen->args[i]);
    }
    return sum;
}

#endif // CSYNTH_GEN_H
