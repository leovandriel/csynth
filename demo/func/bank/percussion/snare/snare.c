//usr/bin/gcc "$0" -o bin/snare -Wall -Wextra -O3 -lm -lportaudio && ./bin/snare "$@"; exit $?
#include "../../../../../src/func/all.h"
#include "../../../../../src/run/play.h"

int main(void)
{
    // Play the same accents on each snare.
    func touch = cycle(_(.85), _(.3), _(.45), _(.3));
    func tight = loop_(.25, snare_tight_touch(touch));
    func crisp = loop_(.25, snare_crisp_touch(touch));
    func deep = loop_(.25, snare_deep_touch(touch));
    func palm = loop_(.25, snare_palm_touch(touch));
    return play(loop_(1, cycle(tight, crisp, deep, palm)));
}
