//usr/bin/gcc "$0" -o bin/comps -Wall -Wextra -O3 -lm -lportaudio && ./bin/comps "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Each note has its own duration in seconds.
    func phrase = seq_rel(D4, _(.5), F4, _(.25), A4, _(.75));
    return play(mul_(.3, loop_(2, adsr_(.01, .1, .7, .2, 1.5, sine(phrase)))));
}
