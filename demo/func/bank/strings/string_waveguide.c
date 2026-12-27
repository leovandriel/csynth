//usr/bin/gcc "$0" -o bin/string_waveguide -Wall -Wextra -O3 -lm -lportaudio && ./bin/string_waveguide "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Move the pickup from the bridge toward the middle as the string rings.
    func pickup = glide_(.1, 1.5, _(.08), _(.5));
    func note = string_waveguide(A3, .16, pickup);
    return play_time(5, loop_(2.5, fade_out_(2.5, .4, mul_(.4, note))));
}
