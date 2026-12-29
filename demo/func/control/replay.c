//usr/bin/gcc "$0" -o bin/replay -Wall -Wextra -O3 -lm -lportaudio && ./bin/replay "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(int argc, char **argv)
{
    // Pass output/keys.rec to hear your own track on a different instrument.
    const char *path = argc > 1 ? argv[1] : "demo/func/control/melody.rec";
    Keys keys = {0};
    func melody = typing(&keys, mul_(.3, decay_(.18, triangle(C4))));
    func song = replay(&keys, path, melody);
    if (!song)
    {
        func_free();
        return 1;
    }
    return play(argc > 1 ? song : loop_(3, song));
}
