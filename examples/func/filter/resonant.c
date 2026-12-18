//usr/bin/gcc "$0" -o bin/resonant -Wall -Wextra -O3 -lm -lportaudio && ./bin/resonant "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // The same one-sample strike plays a different note on each reset.
    func frequency = cycle(A4, Cs5, E5, A5, E5, Cs5);
    func ring = resonant(frequency, _(110), impulse_create());
    return play(mul_(7, loop_(.5, ring)));
}
