//usr/bin/gcc "$0" -o bin/abs -Wall -Wextra -O3 -lm -lportaudio && ./bin/abs "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Fold the negative half of a sine upward to hear the octave above.
    func tone = sine(A3);
    func folded = hpf_(30, abs_op(tone));
    return play_time(3, seq_fix_(1.5, decay_(.3, mul_(.45, tone)), decay_(.3, folded)));
}
