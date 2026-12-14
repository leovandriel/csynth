//usr/bin/gcc "$0" -o bin/notes -Wall -Wextra -O3 -lm -lportaudio && ./bin/notes "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // A quarter note lasts half a second at 120 bpm.
    func melody = seq_loop_(.5, C4, D4, E4, C5);
    return play(mul_(.35, triangle(melody)));
}
