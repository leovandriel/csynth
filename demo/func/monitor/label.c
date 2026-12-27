//usr/bin/gcc "$0" -o bin/label -Wall -Wextra -O3 -lm -lportaudio -lSDL2 && ./bin/label "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/viz.h"

int main(void)
{
    func gain = label("gain", kr_range_(0, 1, sine_(.5)));
    func tone = label("tone", mul(gain, sine(A3)));
    return play(mul_(.3, tone), viz());
}
