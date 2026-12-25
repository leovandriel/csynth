//usr/bin/gcc "$0" -o bin/inv -Wall -Wextra -O3 -lm -lportaudio && ./bin/inv "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Fade as 1 / (1 + time), starting at full gain.
    func gain = inv(add_(1, timer(EvalParamPitchTick)));
    return play(mul_(.3, mul(gain, sine(C4))));
}
