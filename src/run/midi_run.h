#ifndef CSYNTH_MIDI_RUN_H
#define CSYNTH_MIDI_RUN_H

#include "../ui/midi.h"
#include "./run.h"

csError midi_run_init(void *context)
{
    return midi_init((MidiContext *)context);
}

csRunOrError midi_run_tick(void *context)
{
    return (csRunOrError)midi_read_broadcast((MidiContext *)context);
}

void midi_run_free(void *context)
{
    midi_free((MidiContext *)context);
}

RunLoop midi_run(MidiChannels channels)
{
    MidiContext *device = malloc_(sizeof(MidiContext));
    if (device)
    {
        *device = (MidiContext){.channels = channels};
    }
    return (RunLoop){
        .init = midi_run_init,
        .tick = midi_run_tick,
        .free = midi_run_free,
        .context = device,
        .manage_context = true,
    };
}

/** Route the default device to one or more caller-owned channels. */
#define midi(...) midi_run((MidiChannels){.channel = {NULL, __VA_ARGS__}})

#endif // CSYNTH_MIDI_RUN_H
