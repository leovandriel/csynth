//usr/bin/gcc "$0" -o bin/resonant -Wall -Wextra -O3 -lm -lportaudio && ./bin/resonant "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Feed short bursts of noise through a resonant filter.
    func burst = decay_(.06, white());
    func ring = resonant_(1200, 4, burst);
    return play(mul_(.12, loop_(.5, ring)));
}
