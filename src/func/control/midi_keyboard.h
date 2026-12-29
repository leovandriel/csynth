#ifndef CSYNTH_MIDI_KEYBOARD_H
#define CSYNTH_MIDI_KEYBOARD_H

#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../event/midi_state.h"

// Only the note being played sees its pitch and velocity.
static double midi_keyboard_sample(Gen *voice, Eval *eval, double ratio, double velocity)
{
    Eval local;
    if (!eval)
    {
        local = (Eval){.compute_flag = true};
        eval = &local;
    }
    double tick = eval->params[EvalParamPitchTick];
    double touch = eval->params[EvalParamVelocity];
    eval->params[EvalParamPitchTick] = tick * ratio;
    eval->params[EvalParamVelocity] = velocity;
    double output = gen_eval(voice, eval);
    eval->params[EvalParamPitchTick] = tick;
    eval->params[EvalParamVelocity] = touch;
    return output;
}

typedef struct
{
    uint8_t key;
    double hits, ratio;
} MidiVoice;

typedef struct
{
    const Midi *midi;
    uint64_t revision;
    MidiVoice voices[];
} MidiKeyboard;

// Keep the newest held keys. Each uninterrupted note stays on its generator,
// even when a different note is released or the order of the chord changes.
static void midi_keyboard_update(MidiKeyboard *keyboard, size_t count, Gen **args)
{
    const Midi *midi = keyboard->midi;
    keyboard->revision = midi->revision;
    size_t first = midi->held_count > count ? midi->held_count - count : 0;
    bool wanted[MIDI_NOTE_COUNT] = {0};
    for (size_t i = first; i < midi->held_count; i++)
    {
        wanted[midi->held[i]] = true;
    }
    for (size_t i = 0; i < count; i++)
    {
        MidiVoice *v = &keyboard->voices[i];
        if (v->hits && wanted[v->key] && v->hits == midi->pads[v->key].hits)
        {
            wanted[v->key] = false;
        }
        else
        {
            v->hits = 0;
        }
    }
    size_t slot = 0;
    for (size_t i = first; i < midi->held_count; i++)
    {
        int key = midi->held[i];
        if (wanted[key])
        {
            while (keyboard->voices[slot].hits)
            {
                slot++;
            }
            keyboard->voices[slot] = (MidiVoice){key, midi->pads[key].hits, exp2((key - 60) / 12.)};
            gen_reset(args[slot]);
        }
    }
}

static double midi_keyboard_eval(size_t count, Gen **args, Eval *eval, void *context)
{
    MidiKeyboard *keyboard = context;
    const Midi *midi = keyboard->midi;
    if (keyboard->revision != midi->revision)
    {
        midi_keyboard_update(keyboard, count, args);
    }
    if (!midi->held_count)
    {
        return 0;
    }
    double sum = 0;
    for (size_t i = 0; i < count; i++)
    {
        const MidiVoice *v = &keyboard->voices[i];
        if (v->hits)
        {
            sum += midi_keyboard_sample(args[i], eval, v->ratio, midi->pads[v->key].velocity);
        }
    }
    return sum;
}

/** Play up to count notes. The voice can use velocity() to shape its sound. */
Func *midi_keyboard_create(const Midi *midi, size_t count, Func *input)
{
    if (!midi || !input || !count || count > MIDI_NOTE_COUNT)
    {
        return error_null(csErrorInvalidArgument);
    }
    size_t size = sizeof(MidiKeyboard) + count * sizeof(MidiVoice);
    MidiKeyboard *initial = calloc_(1, size);
    if (!initial)
    {
        return error_null(csErrorMemoryAlloc);
    }
    initial->midi = midi;
    Func *mix = func_create_args(NULL, midi_keyboard_eval, NULL, NULL, size, initial, FuncFlagNone, count, NULL, "voice");
    free_(initial);
    if (mix)
    {
        for (size_t i = 0; i < count; i++)
        {
            mix->args[i] = input;
        }
    }
    return mix;
}

#endif // CSYNTH_MIDI_KEYBOARD_H
