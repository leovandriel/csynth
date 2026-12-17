//usr/bin/gcc "$0" -o bin/electric -Wall -Wextra -O3 -lm -lportaudio && ./bin/electric "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Accent a different note each time the four-note phrase repeats.
    func notes = cycle(E4, G4, B4, D5);
    func touch = cycle(_(.9), _(.45), _(.55));
    return play_time(6, loop_(.5, smooth_(.5, .45, piano_electric_touch(notes, touch))));
}
