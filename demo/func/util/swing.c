//usr/bin/gcc "$0" -o bin/swing -Wall -Wextra -O3 -lm -lportaudio && ./bin/swing "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // The kick stays on the beat. Listen for the second hat moving later.
    func beat = add(loop_(.5, bdrum()), loop_(.25, hihat()));
    return play(mul_(.5, swing_(.5, .6, beat)));
}
