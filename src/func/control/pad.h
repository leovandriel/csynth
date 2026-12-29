#ifndef CSYNTH_PAD_H
#define CSYNTH_PAD_H

#include "../../event/midi_state.h"
#include "../gen/field.h"
#include "../time/times.h"

/** A pad rings past note-off and restarts with the next strike. */
Func *pad(Midi *midi, unsigned number, Func *input)
{
    if (!midi || number >= MIDI_NOTE_COUNT)
    {
        return error_null(csErrorInvalidArgument);
    }
    MidiPad *p = &midi->pads[number];
    return mul(field(&p->velocity), restart(continuous(changed(field(&p->hits))), input));
}

#endif // CSYNTH_PAD_H
