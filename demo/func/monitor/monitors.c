//usr/bin/gcc "$0" -o bin/monitors -Wall -Wextra -O3 -lm -lportaudio && ./bin/monitors "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/report.h"

int main(void)
{
    // Report the pitch and gain as each note starts.
    func frequency = label("Hz", seq_loop_(.5, D4, F4, A4, C5));
    func gain = label("gain", seq_loop_(.5, _(.3), _(.1)));
    return play(mul(gain, sine(frequency)), report_run(stderr));
}
