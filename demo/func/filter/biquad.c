//usr/bin/gcc "$0" -o bin/biquad -Wall -Wextra -O3 -lm -lportaudio -lportmidi && ./bin/biquad "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/midi_run.h"
#include "../../../src/run/play.h"
#include "../../../src/run/report.h"

int main(void)
{
    Midi controls = {0};
    static Trace hz, q;
    // white noise through a band-pass filter with midi knob for frequency and qfactor
    func frequency = observe(&hz, knob_ex_(&controls, 70, 20000, 1));
    func qfactor = observe(&q, knob_ex_(&controls, 71, .001, 100));
    func tone = bandpass(frequency, qfactor, white());
    return play(mul_(.5, tone), midi(&controls), report_run(stderr, &hz, "frequency"), report_run(stderr, &q, "qfactor"));
}
