#ifndef CSYNTH_MIDI_STATE_H
#define CSYNTH_MIDI_STATE_H

#include <math.h>
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>

typedef enum
{
    MidiTypeNoteOff = 0x8,
    MidiTypeNoteOn = 0x9,
    MidiTypePolyphonicPressure = 0xA,
    MidiTypeController = 0xB,
    MidiTypeProgramChange = 0xC,
    MidiTypeChannelPressure = 0xD,
    MidiTypePitchBend = 0xE,
    MidiTypeSystem = 0xF,
} MidiType;

#define MIDI_CHANNEL_COUNT 16
#define MIDI_NOTE_COUNT 128

typedef struct
{
    double hits, gate, velocity, pressure;
} MidiPad;

/** One caller-owned channel. Zero-initialize before playing. */
typedef struct
{
    double cc[MIDI_NOTE_COUNT], bend, program, pressure;
    MidiPad pads[MIDI_NOTE_COUNT];
    // Safe to read outside the rendering thread. Released notes read zero.
    atomic_uchar down[MIDI_NOTE_COUNT];
    // Held keys in press order, oldest first. Retriggers move to the end.
    uint8_t held[MIDI_NOTE_COUNT];
    size_t held_count;
    uint64_t revision; // Changes only on note events.
} Midi;

static inline void midi_state_release(Midi *midi)
{
    while (midi->held_count)
    {
        unsigned key = midi->held[--midi->held_count];
        midi->pads[key].gate = 0;
        atomic_store_explicit(&midi->down[key], 0, memory_order_relaxed);
    }
    midi->revision++;
}

static inline void midi_state_note(Midi *midi, unsigned key, double velocity)
{
    if (key >= MIDI_NOTE_COUNT)
    {
        return;
    }
    MidiPad *pad = &midi->pads[key];
    if (pad->gate)
    {
        for (size_t i = 0; i < midi->held_count; i++)
        {
            if (midi->held[i] == key)
            {
                midi->held_count--;
                memmove(&midi->held[i], &midi->held[i + 1], midi->held_count - i);
                break;
            }
        }
    }
    uint8_t level = 0;
    pad->gate = velocity > 0;
    if (pad->gate)
    {
        midi->held[midi->held_count++] = key;
        pad->velocity = velocity;
        pad->hits++;
        level = (uint8_t)fmin(127, fmax(1, velocity * 127 + .5));
    }
    atomic_store_explicit(&midi->down[key], level, memory_order_relaxed);
    midi->revision++;
}

/** Apply one wire message on the rendering thread. */
static inline void midi_state_receive(Midi *midi, MidiType type, uint8_t data1, uint8_t data2)
{
    if (data1 >= MIDI_NOTE_COUNT || data2 >= MIDI_NOTE_COUNT)
    {
        return;
    }
    int n = data1;
    double value = data2 / 127.;
    switch (type)
    {
    case MidiTypeNoteOn:
    case MidiTypeNoteOff:
        midi_state_note(midi, n, type == MidiTypeNoteOn ? value : 0);
        break;
    case MidiTypePolyphonicPressure:
        midi->pads[n].pressure = value;
        break;
    case MidiTypeController:
        midi->cc[n] = value;
        break;
    case MidiTypeProgramChange:
        midi->program = n / 127.;
        break;
    case MidiTypeChannelPressure:
        midi->pressure = n / 127.;
        break;
    case MidiTypePitchBend:
        midi->bend = ((data2 << 7) | n) / 16383.;
        break;
    case MidiTypeSystem:
        break;
    }
}

#endif // CSYNTH_MIDI_STATE_H
