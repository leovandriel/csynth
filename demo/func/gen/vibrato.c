//usr/bin/gcc "$0" -o bin/vibrato -Wall -Wextra -O3 -lm -lportaudio && ./bin/vibrato "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

static double vibrato(double time, CS_UNUSED void *context)
{
    return sin(2 * M_PI * 440 * time + sin(2 * M_PI * 5 * time));
}

int main(void)
{
    // wrap_ supplies elapsed time in seconds to a custom oscillator.
    return play(mul_(.3, wrap_(vibrato, NULL)));
}
