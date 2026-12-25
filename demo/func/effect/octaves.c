//usr/bin/gcc "$0" -o bin/octaves -Wall -Wextra -O3 -lm -lportaudio && ./bin/octaves "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Compare C3 alone with C3, C4, C5 and C6 together.
    func tone = sine(C3);
    func organ = octaves_(4, -2, tone);
    func phrase = seq_loop_(1, decay_(.3, tone), decay_(.3, organ));
    return play(mul_(.35, phrase));
}
