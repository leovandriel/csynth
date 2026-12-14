//usr/bin/gcc "$0" -o bin/choose -Wall -Wextra -O3 -lm -lportaudio && ./bin/choose "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Pick one pitch per pluck. Change the seed for a different melody.
    func note = choose_seed(42, D4, F4, A4, C5, E5);
    func string = karplus_strong_(note, .18);
    return play(mul_(.55, loop_(.375, string)));
}
