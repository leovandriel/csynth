//usr/bin/gcc "$0" -o bin/pad -Wall -Wextra -O3 -lm -lportaudio -lportmidi && ./bin/pad "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/midi_run.h"

int main(void)
{
    // Play MIDI note 40 on channel 10.
    func note = pad(10, 40, decay_(.5, sine(C4)));
    return play_midi(note);
}
