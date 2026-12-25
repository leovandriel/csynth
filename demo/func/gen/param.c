//usr/bin/gcc "$0" -o bin/param -Wall -Wextra -O3 -lm -lportaudio && ./bin/param "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Turn the pitch clock into cycles per sample for a 440 Hz saw wave.
    func tick = param(EvalParamPitchTick);
    return play(mul_(.25, saw_create(mul(A4, tick))));
}
