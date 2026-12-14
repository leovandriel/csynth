//usr/bin/gcc "$0" -o bin/fps -Wall -Wextra -O3 -lm -lportaudio && ./bin/fps "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "./report.h"

int main(void)
{
    // Try replacing the chord with a single oscillator.
    report_values();
    func chord = avg(sine(C4), sine(E4), sine(G4));
    return play(fps("Evaluations per sample", mul_(.35, chord)));
}
