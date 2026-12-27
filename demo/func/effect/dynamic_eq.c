//usr/bin/gcc "$0" -o bin/dynamic_eq -Wall -Wextra -O3 -lm && ./bin/dynamic_eq "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/io/writer.h"

static func pluck(func pitch)
{
    return fade_out_(.24, .025, electric_string(pitch));
}

int main(void)
{
    // Listen for the edge of the bend, then the short notes that follow.
    func bend = electric_string(glide_(.12, .35, D6, E6));
    func run = seq_fix_(.25, pluck(B5), pluck(G5), pluck(D5), pluck(E5));
    func phrase = seq_abs(_(0), fade_out_(1.45, .06, bend), _(1.5), run);
    func amp = guitar_cabinet(tanh_fast(mul_(9, phrase)));

    // Repeat the same phrase on the sampler clock. Match the loudness
    // of this example with 1.9 dB of makeup gain on the second pass.
    func dry[2] = {share(loop_(3, reverb_(.21, .16, amp))), share(loop_(3, reverb_(.28, .16, amp)))};
    func wet[2] = {dry[0], dry[1]};
    dynamic_eq_stereo_(3100, 1.3, -16, 4, wet);
    double makeup = pow(10, 1.9 / 20);
    func left = seq_fix_(3, dry[0], mul_(makeup, wet[0]));
    func right = seq_fix_(3, dry[1], mul_(makeup, wet[1]));
    return write_stereo(6, "output/dynamic_eq.wav", mul_(.064, left), mul_(.064, right));
}
