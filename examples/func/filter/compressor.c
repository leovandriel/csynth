//usr/bin/gcc "$0" -o bin/compressor -Wall -Wextra -O3 -lm -lportaudio && ./bin/compressor "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Listen for the smaller difference between the soft and loud notes.
    func note = decay_(.2, sine(A3));
    func pair = seq_fix_(.5, mul_(.15, note), note);
    func compressed = compressor_(.2, .9, .002, .08, pair);
    return play(mul_(.7, seq_loop_(1, pair, compressed)));
}
