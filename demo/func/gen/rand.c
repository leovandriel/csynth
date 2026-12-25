//usr/bin/gcc "$0" -o bin/rand -Wall -Wextra -O3 -lm -lportaudio && ./bin/uniform "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // rand_create gives values in [0, 1]. Center the noise around zero.
    func noise = ar(rand_create());
    return play(mul_(.2, noise));
}
