//usr/bin/gcc "$0" -o bin/pick -Wall -Wextra -O3 -lm -lportaudio && ./bin/pick "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Climb four notes per second and wrap without restarting the oscillator.
    func index = mul_(4, timer(EvalParamTempoTick));
    func note = pick(index, D4, F4, A4, C5);
    return play(mul_(.35, sine(note)));
}
