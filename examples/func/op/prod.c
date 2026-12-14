//usr/bin/gcc "$0" -o bin/prod -Wall -Wextra -O3 -lm -lportaudio && ./bin/prod "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Repeated multiplication gives a smooth exponential fade.
    func gain = prod(_(.9999));
    return play(mul_(.4, loop_(1.5, mul(gain, sine(E4)))));
}
