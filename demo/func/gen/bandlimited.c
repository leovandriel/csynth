//usr/bin/gcc "$0" -o bin/bandlimited -Wall -Wextra -O3 -lm && ./bin/bandlimited "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/io/writer.h"

// Each pair starts with the original oscillator. Listen for faint tones
// sliding down as the pitch rises, then compare the band-limited version.
static func slide(func (*oscillator)(func))
{
    func pitch = linear_env_(2, 440, 3520);
    return rounded_(0, .02, 1.96, 2, oscillator(pitch));
}

int main(void)
{
    func squares = seq_fix_(2.25, slide(square), slide(bandlimited_square));
    func saws = seq_fix_(2.25, slide(saw), slide(bandlimited_saw));
    func comparison = seq_fix_(4.5, mul_(.045, squares), mul_(.078, saws));
    return write_mono(9, "output/bandlimited.wav", comparison);
}
