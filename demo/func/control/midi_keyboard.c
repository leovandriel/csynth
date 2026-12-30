//usr/bin/gcc "$0" -o bin/midi_keyboard -Wall -Wextra -O3 -lm -lportaudio -lportmidi && ./bin/midi_keyboard "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/midi_run.h"
#include "../../../src/run/play.h"

int main(void)
{
    Midi keys = {0};
    return play(notes(&keys, piano_electric(C4)), midi(&keys));
}
