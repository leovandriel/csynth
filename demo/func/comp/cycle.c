//usr/bin/gcc "$0" -o bin/cycle -Wall -Wextra -O3 -lm -lportaudio && ./bin/cycle "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Each pluck advances one step. The inner cycle alternates the last note.
    func notes = cycle(D4, A4, F4, cycle(E4, C5));
    func pluck = decay_(.12, triangle(notes));
    return play(mul_(.4, loop_(.3, pluck)));
}
