//usr/bin/gcc "$0" -o bin/partials -Wall -Wextra -O3 -lm -lportaudio && ./bin/partials "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // A little bell. The higher tones fall between harmonics and fade first.
    Partial bell[] = {
        {.ratio = 1, .gain = .38, .decay = 1.1},
        {.ratio = 2.71, .gain = .20, .decay = 2.4},
        {.ratio = 5.15, .gain = .09, .decay = 5},
        {.ratio = 8.42, .gain = .04, .decay = 9},
    };
    func chime = partials(E5, ARRAY_ARGS(bell));
    return play_time(4, fade_in_(.001, chime));
}
