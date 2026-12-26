//usr/bin/gcc "$0" -o bin/electric_string -Wall -Wextra -O3 -lm -lportaudio && ./bin/electric_string "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Play the same bend twice, moving the pickup closer to the bridge.
    func bend = glide_(.25, .55, D4, E4);
    func pickup = cycle(_(.28), _(.08));
    func note = electric_string_at(bend, _(.192), pickup);
    return play_time(5, loop_(2.5, fade_out_(2.5, .4, note)));
}
