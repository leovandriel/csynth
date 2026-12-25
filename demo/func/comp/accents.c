//usr/bin/gcc "$0" -o bin/accents -Wall -Wextra -O3 -lm -lportaudio && ./bin/accents "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // The quiet taps use the same snare as the two accented strokes.
    func snare = accents_("  2 9  3   28  4", .125, snare_crisp_touch);
    return play(loop_(2, snare));
}
