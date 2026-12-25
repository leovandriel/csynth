//usr/bin/gcc "$0" -o bin/sum -Wall -Wextra -O3 -lm -lportaudio && ./bin/sum "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Accumulate the pitch tick to build a linear sweep from 220 to 440 Hz.
    func elapsed = sum(param(EvalParamPitchTick));
    func frequency = add_(220, mul_(110, elapsed));
    return play(mul_(.3, loop_(2, sine(frequency))));
}
