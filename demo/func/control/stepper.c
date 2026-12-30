//usr/bin/gcc "$0" -o bin/stepper -Wall -Wextra -O3 -lm -lportaudio && ./bin/stepper "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // Press + or - to change the pitch by one semitone.
    func steps = sub(presses(&keys, '+'), presses(&keys, '-'));
    func tone = pitch_shift_ratio(steps, _(12), sine(C4));
    return play(mul_(.3, tone), computer(&keys));
}
