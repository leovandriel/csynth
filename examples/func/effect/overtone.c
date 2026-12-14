//usr/bin/gcc "$0" -o bin/overtone -Wall -Wextra -O3 -lm -lportaudio && ./bin/overtone "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Compare the fundamental with four stacked octaves.
    func tone = sine(C3);
    func organ = overtone_(4, -2, tone);
    func phrase = seq_loop_(1, decay_(.3, tone), decay_(.3, organ));
    return play(mul_(.35, phrase));
}
