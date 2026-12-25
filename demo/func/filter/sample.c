//usr/bin/gcc "$0" -o bin/sample -Wall -Wextra -O3 -lm -lportaudio && ./bin/sample "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Pick a random frequency once and hold it until the loop restarts.
    func frequency = add_(220, mul_(440, sample_create(rand_create())));
    func note = decay_(.1, sine(frequency));
    return play(mul_(.4, loop_(.3, note)));
}
