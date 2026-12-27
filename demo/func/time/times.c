//usr/bin/gcc "$0" -o bin/times -Wall -Wextra -O3 -lm -lportaudio && ./bin/times "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // A timer counts seconds. The tempo clock speeds up with tempo_.
    func seconds = timer(EvalParamTempoTick);
    func rise = sine(add_(220, mul_(220, seconds)));
    func sweep = loop_(1, rise);
    return play(mul_(.3, seq_loop_(2, sweep, tempo_(2, sweep))));
}
