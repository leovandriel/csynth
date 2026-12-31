#ifndef CSYNTH_LOOPER_H
#define CSYNTH_LOOPER_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../mem/buffer.h"

typedef struct
{
    Buffer buffer;
    size_t index;
    bool recording;
} LooperContext;

static double looper_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context)
{
    LooperContext *loop = context;
    bool record = gen_eval(args[0], eval) > 0;
    double tick = gen_eval(args[1], eval);
    double input = gen_eval(args[2], eval);
    Buffer *buffer = &loop->buffer;
    if (!eval || eval->compute_flag || !buffer->size)
    {
        buffer_resize(buffer, buffer_sample_count(1, tick), &loop->index);
    }
    if (!buffer->size)
    {
        return 0;
    }
    if (record)
    {
        if (!loop->recording)
        {
            buffer_fill(buffer);
        }
        buffer->samples[loop->index] = input;
    }
    loop->recording = record;
    double output = buffer->samples[loop->index];
    if (++loop->index >= buffer->size)
    {
        loop->index = 0;
    }
    return output;
}

static void looper_reset(void *context, CS_UNUSED const void *initial)
{
    LooperContext *loop = context;
    buffer_reset(&loop->buffer, &loop->index);
    loop->recording = false;
}

static void looper_free(CS_UNUSED size_t count, void *context)
{
    buffer_free(&((LooperContext *)context)->buffer);
}

/** A positive gate records the running input. Each new take clears the
 * old audio and keeps the loop's position. A closed gate plays the loop. */
Func *looper_create(Func *gate, Func *tick, Func *input)
{
    Func *f = func_create(NULL, looper_eval, looper_free, NULL, sizeof(LooperContext), NULL, FuncFlagNone, gate, tick, input);
    return func_with_reset(f, looper_reset);
}

#endif // CSYNTH_LOOPER_H
