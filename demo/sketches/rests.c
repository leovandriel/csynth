//usr/bin/gcc "$0" -o bin/rests -Wall -Wextra -O3 -lm -lportaudio && ./bin/rests "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/play.h"

static func note(func frequency) { return decay_(.035, triangle(frequency)); }

int main(void)
{
    // Three pairs of notes, from low to high.
    func phrase = seq_loop_(.25, note(D4), note(F4), note(A4), note(C5), note(E5), note(G5));

    // Play for half a second, then rest for half a second.
    func restart = seq_loop_(.5, phrase, ZERO);            // low, low, low
    func resume = seq_loop_(.5, continuous(phrase), ZERO); // low, middle, high
    func mute = mul(seq_loop_(.5, ONE, ZERO), phrase);     // low, high, middle

    return play_time(9, mul_(.3, seq_fix_(3, restart, resume, mute)));
}
