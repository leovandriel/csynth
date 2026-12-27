//usr/bin/gcc "$0" -o bin/monitors -Wall -Wextra -O3 -lm -lportaudio && ./bin/monitors "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "./report.h"

int main(void)
{
    // Read the frequency as each note starts and see the work per sample.
    report_values();
    func frequency = gauge("Hz", seq_loop_(.5, D4, F4, A4, C5));
    return play(fps("evals", mul_(.3, sine(frequency))));
}
