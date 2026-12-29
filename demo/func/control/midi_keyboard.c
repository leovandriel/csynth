//usr/bin/gcc "$0" -o bin/midi_keyboard -Wall -Wextra -O3 -lm -lportaudio -lportmidi && ./bin/midi_keyboard "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/midi_run.h"
#include "../../../src/run/play.h"

int main(void)
{
    Midi keys = {0};
    // Let the instrument shape both tone and volume from each note's velocity.
    func tone = piano_electric_touch(C0, velocity());
    func synth = midi_keyboard_voice(1, tone);
    return play(synth, midi(&keys));
}
