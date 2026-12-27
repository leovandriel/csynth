//usr/bin/gcc "$0" -o bin/adsr -Wall -Wextra -O3 -lm -lportaudio && ./bin/adsr "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Attack, decay, sustain level, release, total duration.
    func note = adsr_(.15, .2, .4, .35, 1.2, triangle(A3));
    return play(mul_(.5, loop_(1.5, note)));
}
