#ifndef CSYNTH_MIDI_INPUT_H
#define CSYNTH_MIDI_INPUT_H

#include "./control_queue.h"
#include "./midi_state.h"

/** The reader maps wire channels to caller-owned destinations. */
typedef struct
{
    Midi *channel[MIDI_CHANNEL_COUNT + 1]; // Public channels start at one.
} MidiChannels;

static void midi_input_apply(ControlEvent *event, void *target)
{
    if (event->key.type == ControlEventTypeAllNotesOff)
    {
        midi_state_release(target);
    }
    else
    {
        midi_state_receive(target, event->key.midi);
    }
}

static inline void midi_input_release(Midi *target)
{
    ControlEvent release = {.key.type = ControlEventTypeAllNotesOff};
    control_queue_send((ControlMessage){release, midi_input_apply, target}, true);
}

// Resolve on the producer. The reader and its channel map can go away
// before the queue drains. Only the caller's Midi must outlive playback.
static inline void midi_input_send(const MidiChannels *channels, double time, MidiType type, uint8_t channel, uint8_t data1, uint8_t data2)
{
    if (channel >= MIDI_CHANNEL_COUNT)
    {
        return;
    }
    Midi *target = channels->channel[channel + 1];
    ControlEvent event = control_event_midi(time, type, channel, data1, data2);
    bool sent = control_queue_send((ControlMessage){event, midi_input_apply, target}, false);
    if (!sent && target && event.key.midi.type == MidiTypeNoteOff)
    {
        midi_input_release(target);
    }
}

#endif // CSYNTH_MIDI_INPUT_H
