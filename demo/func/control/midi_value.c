//usr/bin/gcc "$0" -o bin/midi_value -Wall -Wextra -O3 -lm -lportaudio -lportmidi && ./bin/midi_value "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/midi_run.h"
#include "../../../src/run/play.h"

int main(void)
{
    Midi m = {0};
    func tone = sine(knob_ex(&m, 70, C0, C9));
    return play(tone, midi(&m));
}
