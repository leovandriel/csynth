//usr/bin/gcc "$0" -o bin/print -Wall -Wextra -O3 -lm -lportaudio && ./bin/print "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Each note prints its name when it first sounds.
    func low = print("D", decay_(.15, sine(D4)));
    func high = print("A", decay_(.15, sine(A4)));
    return play(mul_(.4, seq_loop_(.5, low, high)));
}
