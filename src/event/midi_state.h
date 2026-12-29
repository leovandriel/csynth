#ifndef CSYNTH_MIDI_STATE_H
#define CSYNTH_MIDI_STATE_H

#include <string.h>

#include "./control_event.h"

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
    // Held keys in press order, oldest first. Retriggers move to the end.
    uint8_t held[MIDI_NOTE_COUNT];
    size_t held_count;
    uint64_t revision; // Changes only on note events.
} Midi;

static inline void midi_state_release(Midi *midi)
{
    while (midi->held_count)
    {
        midi->pads[midi->held[--midi->held_count]].gate = 0;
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
    pad->gate = velocity > 0;
    if (pad->gate)
    {
        midi->held[midi->held_count++] = key;
        pad->velocity = velocity;
        pad->hits++;
    }
    midi->revision++;
}

/** Apply one wire message on the rendering thread. */
static inline void midi_state_receive(Midi *midi, MidiKey key)
{
    if (key.data1 >= MIDI_NOTE_COUNT || key.data2 >= MIDI_NOTE_COUNT)
    {
        return;
    }
    int n = key.data1;
    double value = key.data2 / 127.;
    switch (key.type)
    {
    case MidiTypeNoteOn:
    case MidiTypeNoteOff:
        midi_state_note(midi, n, key.type == MidiTypeNoteOn ? value : 0);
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
        midi->bend = ((key.data2 << 7) | n) / 16383.;
        break;
    case MidiTypeSystem:
        break;
    }
}

/**
 * @brief Full state of a MIDI device, used as a cache by function evaluation.
 */
typedef struct
{
    /** @brief NoteOn state for each note on each channel. */
    uint8_t noteOn[MIDI_CHANNEL_COUNT * MIDI_NOTE_COUNT];
    /** @brief Polyphonic pressure state for each note on each channel. */
    uint8_t polyphonicPressure[MIDI_CHANNEL_COUNT * MIDI_NOTE_COUNT];
    /** @brief Controller values normalized once on delivery for audio-rate reads. */
    double controller[MIDI_CHANNEL_COUNT * MIDI_NOTE_COUNT];
    /** @brief Program change state for each channel. */
    uint8_t programChange[MIDI_CHANNEL_COUNT];
    /** @brief Channel pressure state for each channel. */
    uint8_t channelPressure[MIDI_CHANNEL_COUNT];
    /** @brief Pitch bend state for each channel. */
    uint16_t pitchBend[MIDI_CHANNEL_COUNT];
} MidiState;

static MidiState midi_state_global = {0};

/**
 * @brief Get the MIDI state for a given type, channel, and data1.
 *
 * @param type The type of MIDI event.
 * @param channel The MIDI channel.
 * @param data1 The first data byte.
 * @return The MIDI state as a double.
 */
double midi_state_get(MidiType type, uint8_t channel, uint8_t data1)
{
    switch (type)
    {
    case MidiTypeNoteOff:
        break;
    case MidiTypeNoteOn:
        return (double)midi_state_global.noteOn[channel * MIDI_NOTE_COUNT + data1] / 127.0;
    case MidiTypePolyphonicPressure:
        return (double)midi_state_global.polyphonicPressure[channel * MIDI_NOTE_COUNT + data1] / 127.0;
    case MidiTypeController:
        return midi_state_global.controller[channel * MIDI_NOTE_COUNT + data1];
    case MidiTypeProgramChange:
        return (double)midi_state_global.programChange[channel] / 127.0;
    case MidiTypeChannelPressure:
        return (double)midi_state_global.channelPressure[channel] / 127.0;
    case MidiTypePitchBend:
        return (double)midi_state_global.pitchBend[channel] / 16383.0;
    case MidiTypeSystem:
        break;
    }
    return 0.0;
}

void midi_state_set(MidiType type, uint8_t channel, uint8_t data1, uint8_t data2)
{
    switch (type)
    {
    case MidiTypeNoteOff:
        midi_state_global.noteOn[channel * MIDI_NOTE_COUNT + data1] = 0;
        break;
    case MidiTypeNoteOn:
        midi_state_global.noteOn[channel * MIDI_NOTE_COUNT + data1] = data2;
        break;
    case MidiTypePolyphonicPressure:
        midi_state_global.polyphonicPressure[channel * MIDI_NOTE_COUNT + data1] = data2;
        break;
    case MidiTypeController:
        midi_state_global.controller[channel * MIDI_NOTE_COUNT + data1] = (double)data2 / 127.0;
        break;
    case MidiTypeProgramChange:
        midi_state_global.programChange[channel] = data1;
        break;
    case MidiTypeChannelPressure:
        midi_state_global.channelPressure[channel] = data1;
        break;
    case MidiTypePitchBend:
        midi_state_global.pitchBend[channel] = (data2 << 7) | data1;
        break;
    case MidiTypeSystem:
        break;
    }
}

#endif // CSYNTH_MIDI_STATE_H
