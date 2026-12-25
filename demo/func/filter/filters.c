//usr/bin/gcc "$0" -o bin/filters -Wall -Wextra -O3 -lm -lportaudio && ./bin/filters "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Sweep the cutoff through the harmonics of a saw wave.
    func cutoff = kr_range_(150, 3000, sine_(.25));
    return play(mul_(.35, lowpass(cutoff, _(.8), saw(C3))));
}
