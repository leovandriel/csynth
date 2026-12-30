#ifndef CSYNTH_MIDI_KEYBOARD_H
#define CSYNTH_MIDI_KEYBOARD_H

#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../event/midi_state.h"

typedef struct
{
    uint8_t key;
    double hits, ratio, velocity;
} MidiVoice;

typedef struct
{
    const Midi *midi;
    const Func *touch;
    uint64_t revision;
    MidiVoice voices[];
} MidiKeyboard;

// A custom instrument receives one signal at composition time. Each copy
// reads the velocity of its own voice, even after a reset or reassignment.
static double midi_keyboard_touch_eval(__U size_t count, __U Gen **args, __U Eval *eval, void *context)
{
    const double *value = *(const double **)context;
    // TODO(leo): Detect touch outside its voice. For example, share(touch)
    // silently reads zero.
    return value ? *value : 0;
}

// TODO(leo): Bind velocity when building each voice so we can drop the tree
// walk that patches each touch generator's context.
static void midi_keyboard_connect(Gen *gen, const Func *touch, const double *value)
{
    if (gen->func == touch)
    {
        *(const double **)gen->context = value;
        return;
    }
    for (size_t i = 0; i < gen->count; i++)
    {
        midi_keyboard_connect(gen->args[i], touch, value);
    }
}

static int midi_keyboard_init(size_t count, Gen **args, void *context)
{
    MidiKeyboard *keyboard = context;
    for (size_t i = 0; i < count; i++)
    {
        midi_keyboard_connect(args[i], keyboard->touch, &keyboard->voices[i].velocity);
    }
    return csErrorNone;
}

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
            keyboard->voices[slot] = (MidiVoice){key, midi->pads[key].hits, exp2((key - 60) / 12.), midi->pads[key].velocity};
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
    double tick = eval ? eval->params[EvalParamPitchTick] : 0;
    double sum = 0;
    for (size_t i = 0; i < count; i++)
    {
        const MidiVoice *v = &keyboard->voices[i];
        if (v->hits)
        {
            if (eval)
            {
                eval->params[EvalParamPitchTick] = tick * v->ratio;
            }
            double sample = gen_eval(args[i], eval);
            sum += keyboard->touch ? sample : v->velocity * sample;
        }
    }
    if (eval)
    {
        eval->params[EvalParamPitchTick] = tick;
    }
    return sum;
}

static Func *midi_keyboard_build(const Midi *midi, size_t count, Func *input, Func *touch)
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
    initial->touch = touch;
    Func *mix = func_create_args(touch ? midi_keyboard_init : NULL, midi_keyboard_eval, NULL, NULL, size, initial, FuncFlagNone, count, NULL, "voice");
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

/** Play up to count notes, with velocity as gain. */
Func *midi_keyboard_create(const Midi *midi, size_t count, Func *input)
{
    return midi_keyboard_build(midi, count, input, NULL);
}

// TODO(leo): Explore writing touch-sensitive instruments inline without a
// separate C function.
/** Build once, passing velocity to the instrument as an ordinary signal.
 * Keep touch inside the voice. A shared source runs outside all voices. */
Func *midi_keyboard_voice(const Midi *midi, size_t count, Func *(*voice)(Func *touch))
{
    if (!midi || !count || count > MIDI_NOTE_COUNT || !voice)
    {
        return error_null(csErrorInvalidArgument);
    }
    Func *touch = func_create(NULL, midi_keyboard_touch_eval, NULL, NULL, sizeof(const double *), NULL, FuncFlagSkipReset);
    return touch ? midi_keyboard_build(midi, count, voice(touch), touch) : NULL;
}

#endif // CSYNTH_MIDI_KEYBOARD_H
