#ifndef CSYNTH_TRACK_H
#define CSYNTH_TRACK_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../event/control_event.h"
#include "../../io/key_list.h"

/** @see track_create */
typedef struct
{
    ControlEventContext parent;
    /** @brief Linked list of keyboard events. */
    KeyList list;
    /** @brief Filename of the track file. */
    const char *filename;
} TrackContext;

static double track_eval(__U size_t count, Gen **args, Eval *eval, __U void *context_)
{
    // TODO(leo): consider converting to non-func
    return gen_eval(args[0], eval);
}

static void track_handle_event(ControlEvent *event, void *context_)
{
    TrackContext *context = context_;
    if (event->key.type == ControlEventTypeKeyboard)
    {
        KeyboardEvent press = {.key = event->key.keyboard, .time = event->time};
        csError error = key_list_add(&context->list, press);
        error_catch(error);
    }
}

static void track_free(size_t count, void *context_)
{
    TrackContext *context = context_;
    control_event_free(count, context);
    csError error = key_list_write_filename(&context->list, context->filename);
    error_catch(error);
    key_list_clear(&context->list);
}

/**
 * @brief Create a function that records keyboard events to a file.
 *
 * This file can be used to replay the events at a later time, using the replay
 * function.
 *
 * @param filename Filename of the track file.
 * @param input Input function, simply forwarded to output.
 * @return Func* Track function.
 */
Func *track_create(const char *filename, Func *input)
{
    TrackContext initial = {.parent.handle_event = track_handle_event, .filename = filename};
    return func_create(control_event_init, track_eval, track_free, NULL, sizeof(TrackContext), &initial, FuncFlagSkipReset, input);
}

#endif // CSYNTH_TRACK_H
