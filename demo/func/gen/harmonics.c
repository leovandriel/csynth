//usr/bin/gcc "$0" -o bin/harmonics -Wall -Wextra -O3 -lm && ./bin/harmonics "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/io/writer.h"

// Give the upper harmonics a shorter life than the fundamental.
static double overtone(size_t n)
{
    return n == 1 ? 0 : 1.0 / (double)n;
}

static func note(func pitch)
{
    func body = decay_(.58, sine(pitch));
    func attack = decay_(.12, harmonics(pitch, 16, overtone));
    return rounded_(0, .006, .65, .79, add(body, attack));
}

int main(void)
{
    func line = seq_fix_(.8, note(C4), note(G4), note(C5), note(G4));
    return write_mono(3.2, "output/harmonics.wav", mul_(.09, line));
}
