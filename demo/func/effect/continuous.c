//usr/bin/gcc "$0" -o bin/continuous -Wall -Wextra -O3 -lm -lportaudio && ./bin/continuous "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // The envelope restarts every beat. The melody keeps its place.
    func melody = seq_loop_(.25, D4, F4, A4, E5, C5, A4);
    func pluck = decay_(.07, sine(continuous(melody)));
    return play(mul_(.4, loop_(.25, pluck)));
}
