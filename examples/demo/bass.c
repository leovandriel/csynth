//usr/bin/gcc "$0" -o bin/demo_bass -Wall -Wextra -O3 -lm -lportaudio && ./bin/demo_bass "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/play.h"

static func note(func frequency, double touch, double length)
{
    return smooth_(length, length - .055, bass_fingerstyle_at_(frequency, touch, .34));
}

int main(void)
{
    // A bass line for Window Seat.
    func line = seq_abs(
        _(0), note(D2, .91, 1.08),
        _(1.5), note(A1, .68, .23),
        _(1.8), note(D2, .71, .25),
        _(2.1), note(Cs2, .55, .29),

        _(2.4), note(B1, .93, 1.4),
        _(3.9), note(Fs2, .62, .37),
        _(4.5), note(Fs1, .66, .29),

        _(4.8), note(E1, .96, 1.07),
        _(6), note(B1, .6, .24),
        _(6.45), note(E2, .82, .43),
        _(6.9), note(G2, .57, .25),

        _(7.2), note(A1, .9, 1.32),
        _(8.7), note(E2, .73, .24),
        _(9), note(Cs2, .61, .49),

        _(9.6), note(D2, .84, 3.8));
    return play_time(14, line);
}
