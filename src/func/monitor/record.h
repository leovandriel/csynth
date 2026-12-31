#ifndef CSYNTH_RECORD_H
#define CSYNTH_RECORD_H

#include <stdio.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../io/file.h"
#include "../../io/writer.h"

/** @see record_create */
typedef struct
{
    /** @brief Buffer for keeping samples until flush to file. */
    sample_t buffer[WRITER_BUFFER_SIZE];
    /** @brief Current offset in the buffer. */
    size_t offset;
    /** @brief Number of audio frames recorded across all channels. */
    size_t frames;
    /** @brief File handle for output. */
    FILE *file;
    /** @brief Sample rate of the output file. */
    size_t sample_rate;
} RecordContext;

static csError record_header(RecordContext *context, size_t count)
{
    WavHeader header = {0};
    csError error = wav_header_update(&header, context->frames, count, context->sample_rate);
    return error ? error : wav_header_write_file(&header, context->file);
}

static csError record_init(size_t count, CS_UNUSED Gen **args, void *context_)
{
    RecordContext *context = context_;
    return context->sample_rate ? record_header(context, count) : csErrorNone;
}

static double record_eval(size_t count, Gen **args, Eval *eval, void *context_)
{
    RecordContext *context = (RecordContext *)context_;
    // The wall clock first becomes available here. Keep one rate across resets.
    if (!context->frames && !context->sample_rate)
    {
        context->sample_rate = eval ? math_period_samples(eval->wall_tick) : 0;
        csError error = record_header(context, count);
        if (error)
        {
            error_catch(error);
            context->sample_rate = 0;
        }
    }
    double sum = 0.0;
    for (size_t channel = 0; channel < count; channel++)
    {
        double output = gen_eval(args[channel], eval);
        sum += output;
        if (!context->sample_rate)
        {
            continue;
        }
        context->buffer[context->offset++] = sampler_quantize(output);
        if (context->offset == WRITER_BUFFER_SIZE)
        {
            fwrite(context->buffer, sizeof(sample_t), context->offset, context->file);
            context->offset = 0;
        }
    }
    context->frames++;
    return sum;
}

static void record_free(size_t count, void *context_)
{
    RecordContext *context = (RecordContext *)context_;
    if (!context->sample_rate)
    {
        return;
    }
    size_t write_count = fwrite(context->buffer, sizeof(sample_t), context->offset, context->file);
    if (write_count != context->offset)
    {
        error_catch(csErrorFileWrite);
    }
    if (fseek(context->file, 0, SEEK_SET))
    {
        error_catch(csErrorFileSeek);
    }
    csError error = record_header(context, count);
    if (error != csErrorNone)
    {
        error_catch(error);
    }
}

static void record_cleanup(void *initial_)
{
    RecordContext *initial = (RecordContext *)initial_;
    if (fclose_(initial->file) == EOF)
    {
        error_catch(csErrorFileClose);
    }
}

/**
 * @brief Create a function that records samples to a WAV file handle.
 *
 * @param file Output FILE handle.
 * @param sample_rate Output rate, or zero to use the first evaluation's wall tick.
 * @param count Number of channels.
 * @param args Input signals.
 * @return Func* Record function.
 */
Func *record_create(FILE *file, size_t sample_rate, size_t count, Func **args)
{
    RecordContext initial = {
        .file = file,
        .sample_rate = sample_rate,
    };
    return func_create_args(record_init, record_eval, record_free, record_cleanup, sizeof(RecordContext), &initial, FuncFlagSkipReset, count, args, "input");
}

Func *record_filename(const char *filename, size_t sample_rate, size_t count, Func **args)
{
    FILE *file = fopen_(filename, "wb");
    if (file == NULL)
    {
        error_catch_message(csErrorFileOpen, "Failed to open file %s", filename);
        return NULL;
    }
    return record_create(file, sample_rate, count, args);
}

#endif // CSYNTH_RECORD_H
