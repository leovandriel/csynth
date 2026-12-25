//usr/bin/gcc "$0" -o bin/effects -Wall -Wextra -O3 -lm -lportaudio && ./bin/effects "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Two slightly detuned voices beat against each other.
    func tone = sine(A4);
    func pair = add(tone, detune_(.005, ONE, tone));
    return play(mul_(.25, pair));
}
