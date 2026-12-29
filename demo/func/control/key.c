//usr/bin/gcc "$0" -o bin/key -Wall -Wextra -O3 -lm -lportaudio -lportmidi && ./bin/key "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/midi_run.h"
#include "../../../src/run/play.h"

int main(void)
{
    Midi keys = {0};
    // Play MIDI note 50 on channel 1.
    func note = key(&keys, 50, decay_(.5, sine(C4)));
    return play(note, midi(&keys));
}
