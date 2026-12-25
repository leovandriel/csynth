//usr/bin/gcc "$0" -o bin/mul -Wall -Wextra -O3 -lm -lportaudio && ./bin/mul "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Ring modulation produces the sum and difference frequencies.
    func bell = mul(sine(C4), sine(E4));
    return play(mul_(.45, loop_(1, decay_(.3, bell))));
}
