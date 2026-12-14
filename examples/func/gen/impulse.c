//usr/bin/gcc "$0" -o bin/impulse -Wall -Wextra -O3 -lm -lportaudio && ./bin/impulse "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // One sample excites the filter. Increase Q to make the ping longer.
    func ping = lowpass_(1000, 50, impulse_create());
    return play(mul_(3, loop_(.5, ping)));
}
