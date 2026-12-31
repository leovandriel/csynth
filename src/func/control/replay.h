#ifndef CSYNTH_REPLAY_H
#define CSYNTH_REPLAY_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../event/keyboard_state.h"
#include "../../io/key_list.h"

typedef struct
{
    Keys *keys;
    KeyList list;
    KeyboardEvent *current;
    double time;
} ReplayContext;

// TODO(leo): Revisit when replay delivers presses. If both stereo channels
// replay the same recording into the same Keys, each press counts twice.
static double replay_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context)
{
    ReplayContext *replay = context;
    while (replay->current && replay->current->time <= replay->time)
    {
        KeyboardEvent *press = replay->current;
        keyboard_state_press(replay->keys, press->key);
        replay->current = press->next;
    }
    double tick = gen_eval(args[0], eval);
    double input = gen_eval(args[1], eval);
    replay->time += tick;
    return input;
}

static void replay_cleanup(void *initial)
{
    ReplayContext *replay = initial;
    key_list_clear(&replay->list);
}

/** Take ownership of the recording. Reset rewinds the recording and leaves
 * the caller's key counts intact. Tick is measured in seconds per sample. */
Func *replay_create(Keys *keys, KeyList list, Func *tick, Func *input)
{
    if (!keys || !tick || !input)
    {
        key_list_clear(&list);
        return error_null(csErrorInvalidArgument);
    }
    ReplayContext initial = {.keys = keys, .list = list, .current = list.head};
    Func *song = func_create(NULL, replay_eval, NULL, replay_cleanup, sizeof(initial), &initial, FuncFlagNone, tick, input);
    if (!song)
    {
        key_list_clear(&list);
    }
    return song;
}

Func *replay_create_file(Keys *keys, FILE *file, Func *tick, Func *input)
{
    KeyList list = {0};
    if (key_list_read_file(&list, file) != csErrorNone)
    {
        return NULL;
    }
    return replay_create(keys, list, tick, input);
}

Func *replay_create_filename(Keys *keys, const char *filename, Func *tick, Func *input)
{
    KeyList list = {0};
    if (key_list_read_filename(&list, filename) != csErrorNone)
    {
        key_list_clear(&list);
        return NULL;
    }
    return replay_create(keys, list, tick, input);
}

#endif // CSYNTH_REPLAY_H
