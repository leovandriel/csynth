//usr/bin/gcc "$0" -o bin/sq -Wall -Wextra -O3 -lm -lportaudio && ./bin/sq "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Squaring a sine doubles its frequency. Remove the DC offset and match the peak.
    func tone = sine(A3);
    func octave = affine_(-1, 2, sq(tone));
    return play_time(3, mul_(.3, seq_fix_(1.5, decay_(.3, tone), decay_(.3, octave))));
}
