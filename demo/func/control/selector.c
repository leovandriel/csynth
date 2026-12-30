//usr/bin/gcc "$0" -o bin/selector -Wall -Wextra -O3 -lm -lportaudio && ./bin/selector "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // Press space to cycle through three waveforms at the same pitch.
    func voice = pick(presses(&keys, ' '), sine(A3), triangle(A3), saw(A3));
    return play(mul_(.3, voice), computer(&keys));
}
