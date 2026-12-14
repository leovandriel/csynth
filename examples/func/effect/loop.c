//usr/bin/gcc "$0" -o bin/loop -Wall -Wextra -O3 -lm -lportaudio && ./bin/loop "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Restart the pluck twice a second.
    func pluck = decay_(.09, triangle(E4));
    return play(mul_(.45, loop_(.5, pluck)));
}
