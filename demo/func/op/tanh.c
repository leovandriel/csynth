//usr/bin/gcc "$0" -o bin/tanh -Wall -Wextra -O3 -lm -lportaudio && ./bin/tanh "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Soft-clip each sample of the driven oscillator.
    func note = tanh_fast(mul_(2, sine(C4)));
    return play(note);
}
