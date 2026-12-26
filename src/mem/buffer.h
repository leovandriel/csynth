#ifndef CSYNTH_BUFFER_H
#define CSYNTH_BUFFER_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "../mem/alloc.h"
#include "../util/error.h"

typedef double (*buffer_filler)(size_t index, void *context);

/**
 * @brief A (cyclic) sample buffer with dynamic resizing.
 */
typedef struct
{
    /** @brief Array of buffer sample values. */
    double *samples;
    /** @brief Number of samples in the buffer. */
    size_t size;
    /** @brief Maximum number of samples that can be stored in the buffer
     * without resize. */
    size_t capacity;
    /** @brief Function to fill the buffer with samples. */
    buffer_filler filler;
    /** @brief Context for the filler function. */
    void *filler_context;
} Buffer;

/** Count complete samples, preserving the tuning of delay lines. */
size_t buffer_sample_count(double duration, double tick)
{
    double samples = tick > 0 ? duration / tick : 0;
    return samples > 0 && samples < (double)(SIZE_MAX / sizeof(double)) ? (size_t)samples : 0;
}

void buffer_fill(Buffer *buffer)
{
    if (buffer->filler != NULL)
    {
        for (size_t i = 0; i < buffer->size; i++)
        {
            buffer->samples[i] = buffer->filler(i, buffer->filler_context);
        }
    }
    else
    {
        memset(buffer->samples, 0, buffer->size * sizeof(double));
    }
}

/** Discard the audio, keeping storage for the next resize. */
void buffer_reset(Buffer *buffer, size_t *index)
{
    buffer->size = 0;
    *index = 0;
}

static csError buffer_resize_from_zero(Buffer *buffer, size_t size, size_t *index)
{
    if (size > buffer->capacity)
    {
        double *samples = (double *)realloc_(buffer->samples, size * sizeof(double));
        if (samples == NULL)
        {
            return error_type(csErrorMemoryAlloc);
        }
        buffer->samples = samples;
        buffer->capacity = size;
    }
    buffer->size = size;
    buffer_fill(buffer);
    *index = 0;
    return csErrorNone;
}

static void buffer_resize_to_zero(Buffer *buffer, size_t *index)
{
    free_(buffer->samples);
    buffer->samples = NULL;
    buffer->capacity = 0;
    buffer->size = 0;
    *index = 0;
}

static csError buffer_resize_up(Buffer *buffer, size_t size, size_t *index)
{
    if (size > buffer->capacity)
    {
        size_t capacity = size <= SIZE_MAX / sizeof(double) / 2 ? size * 2 : size;
        double *samples = (double *)realloc_(buffer->samples, capacity * sizeof(double));
        if (samples == NULL)
        {
            return error_type(csErrorMemoryAlloc);
        }
        buffer->capacity = capacity;
        buffer->samples = samples;
    }
    size_t diff = buffer->size - *index;
    size_t too = size - diff;
    memmove(buffer->samples + too, buffer->samples + *index, diff * sizeof(double));
    if (buffer->filler != NULL)
    {
        for (size_t i = *index, end = size - diff; i < end; i++)
        {
            buffer->samples[i] = buffer->filler(i, buffer->filler_context);
        }
    }
    else
    {
        size_t gap = size - buffer->size;
        memset(buffer->samples + *index, 0, gap * sizeof(double));
    }
    buffer->size = size;
    return csErrorNone;
}

static void buffer_resize_down(Buffer *buffer, size_t size, size_t *index)
{
    // Keep the last 'size' samples immediately before the write cursor.
    size_t next = *index % size;
    size_t tail = size - next;
    size_t end = *index < size ? buffer->size : *index - next;
    double *samples = buffer->samples;
    if (*index >= size)
    {
        memmove(samples, samples + end, next * sizeof(double));
    }
    memmove(samples + next, samples + end - tail, tail * sizeof(double));
    *index = next;
    buffer->size = size;
}

csError buffer_resize(Buffer *buffer, size_t size, size_t *index)
{
    if (size > SIZE_MAX / sizeof(double))
    {
        return error_type(csErrorMemoryAlloc);
    }
    if (size == buffer->size)
    {
        return csErrorNone;
    }
    if (buffer->size == 0)
    {
        return buffer_resize_from_zero(buffer, size, index);
    }
    if (size == 0)
    {
        buffer_resize_to_zero(buffer, index);
        return csErrorNone;
    }
    if (size > buffer->size)
    {
        return buffer_resize_up(buffer, size, index);
    }
    if (size < buffer->size)
    {
        buffer_resize_down(buffer, size, index);
        return csErrorNone;
    }
    return csErrorNone;
}

void buffer_free(Buffer *buffer)
{
    free_(buffer->samples);
}

#endif // CSYNTH_BUFFER_H
