//usr/bin/gcc "$0" -o bin/ops -Wall -Wextra -O3 -lm -lportaudio && ./bin/ops "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Map a slow sine from [-1, 1] to a positive gain for tremolo.
    func gain = kr_range_(.05, .5, sine_(4));
    return play(mul(gain, triangle(A3)));
}
