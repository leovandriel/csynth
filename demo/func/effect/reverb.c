//usr/bin/gcc "$0" -o bin/reverb -Wall -Wextra -O3 -lm -lportaudio && ./bin/reverb "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Leave the reverb outside the loop so its tail can ring into the next note.
    func bell = decay_(.09, add(sine(D5), mul_(.3, sine(A5))));
    return play(mul_(.35, reverb_(.18, .55, loop_(1.5, bell))));
}
