#ifndef CSYNTH_KEY_H
#define CSYNTH_KEY_H

#include "../../event/midi_state.h"
#include "../comp/comps.h"
#include "../gen/field.h"

/** Hold the sound at its written pitch while this key is down. */
Func *key_create(Midi *midi, unsigned number, Func *input)
{
    if (!midi || number >= MIDI_NOTE_COUNT)
    {
        return error_null(csErrorInvalidArgument);
    }
    MidiPad *p = &midi->pads[number];
    return pick(field(&p->gate), const_(0), mul(field(&p->velocity), restart(changed(field(&p->hits)), input)));
}

#endif // CSYNTH_KEY_H
