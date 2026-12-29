//usr/bin/gcc "$0" -o bin/pad -Wall -Wextra -O3 -lm -lportaudio -lportmidi && ./bin/pad "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/midi_run.h"
#include "../../../src/run/play.h"

int main(void)
{
    Midi keys = {0};
    // Play MIDI note 40 on channel 10.
    func note = pad(&keys, 40, decay_(.5, sine(C4)));
    return play(note, midi([10] = &keys));
}
