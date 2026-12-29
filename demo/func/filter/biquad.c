//usr/bin/gcc "$0" -o bin/biquad -Wall -Wextra -O3 -lm -lportaudio -lportmidi && ./bin/biquad "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/midi_run.h"
#include "../../../src/run/play.h"
#include "../../../src/run/report.h"

int main(void)
{
    Midi m = {0};
    // white noise through a band-pass filter with midi knob for frequency and qfactor
    func frequency = label("frequency", knob_ex_(&m, 70, 20000, 1));
    func qfactor = label("qfactor", knob_ex_(&m, 71, .001, 100));
    func tone = bandpass(frequency, qfactor, white());
    return play(mul_(.5, tone), midi(&m), report_run(stderr));
}
