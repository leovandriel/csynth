//usr/bin/gcc "$0" -o bin/pow -Wall -Wextra -O3 -lm -lportaudio && ./bin/pow "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Every second doubles the frequency. Restart after two octaves.
    func octaves = timer(EvalParamPitchTick);
    func frequency = mul(A3, pow_op(_(2), octaves));
    return play(mul_(.3, loop_(2, sine(frequency))));
}
