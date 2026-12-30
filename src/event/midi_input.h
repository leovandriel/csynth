#ifndef CSYNTH_MIDI_INPUT_H
#define CSYNTH_MIDI_INPUT_H

#include "./control_queue.h"
#include "./midi_state.h"

/** The reader maps wire channels to caller-owned destinations. */
typedef struct
{
    Midi *channel[MIDI_CHANNEL_COUNT + 1]; // Public channels start at one.
} MidiChannels;

static void midi_input_apply(const ControlMessage *message)
{
    midi_state_receive(message->target, message->type, message->key, message->value);
}

static void midi_input_all_off(const ControlMessage *message)
{
    midi_state_release(message->target);
}

static inline void midi_input_release(Midi *target)
{
    control_queue_send((ControlMessage){.target = target, .apply = midi_input_all_off}, true);
}

// The channel map can go away before the queue drains. Only the caller's
// Midi must outlive playback. Wire channels start at zero.
static inline void midi_input_send(const MidiChannels *channels, MidiType type, uint8_t channel, uint8_t data1, uint8_t data2)
{
    if (channel >= MIDI_CHANNEL_COUNT || !channels->channel[channel + 1])
    {
        return;
    }
    Midi *target = channels->channel[channel + 1];
    ControlMessage message = {.target = target, .apply = midi_input_apply, .type = type, .key = data1, .value = data2};
    // A note-on with velocity zero is also a release.
    if (!control_queue_send(message, false) && (type == MidiTypeNoteOff || (type == MidiTypeNoteOn && !data2)))
    {
        midi_input_release(target);
    }
}

#endif // CSYNTH_MIDI_INPUT_H
