//usr/bin/gcc "$0" -o bin/dump -Wall -Wextra -O3 -lm -lportaudio && ./bin/dump "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Print just the first 20 samples of the tone.
    return play(log20(mul_(.3, sine(A4))));
}
