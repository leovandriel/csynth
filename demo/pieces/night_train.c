//usr/bin/gcc "$0" -o bin/night_train -Wall -Wextra -O3 -lm -lportaudio $(command -v sdl2-config >/dev/null && echo -DCSYNTH_CLI_VIZ -lSDL2) && ./bin/night_train "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/cli.h"

// One bar at 96 bpm. Leave out the last two plucks for a little space.
static func bar(func bass, func low, func middle, func high, func reply)
{
    func swell = adsr_(.08, .5, .45, .65, 2.5, sine(bass));
    func a = karplus_strong_(low, .45);
    func b = delay_(.625, karplus_strong_(middle, .35));
    func c = high ? delay_(.9375, karplus_strong_(high, .5)) : ZERO;
    func d = reply ? delay_(1.875, karplus_strong_(reply, .35)) : ZERO;
    return add(mul_(.4, swell), mul_(.45, add(a, b, c, d)));
}

int main(int argc, char **argv)
{
    // Each bar draws from the same sequence, once per phrase.
    // Only the chosen bar advances to its next variation.
    func change = roll_seed(96, 4);
    func first = cycle_by(pick(change, ONE, ZERO, ZERO, ZERO),
                          bar(D2, A3, E4, F4, E4),
                          bar(D2, A3, E4, F4, A4),
                          bar(D2, F3, C4, E4, C5),
                          bar(D2, A3, E4, NULL, NULL));
    func second = cycle_by(pick(change, ZERO, ONE, ZERO, ZERO),
                           bar(Bb1, A3, D4, F4, D4),
                           bar(Bb1, A3, D4, F4, C5),
                           bar(G2, Bb3, D4, F4, A4),
                           bar(G2, D4, A4, NULL, NULL));
    func third = cycle_by(pick(change, ZERO, ZERO, ONE, ZERO),
                          bar(F2, C4, E4, A4, E4),
                          bar(F2, C4, E4, A4, G4),
                          bar(A2, C4, G4, A4, E5),
                          bar(F2, C4, A4, NULL, NULL));
    func fourth = cycle_by(pick(change, ZERO, ZERO, ZERO, ONE),
                           bar(C2, G3, D4, E4, D4),
                           bar(C2, G3, D4, E4, G4),
                           bar(C2, Bb3, D4, G4, E4),
                           bar(C2, G3, D4, NULL, NULL));

    // Let the echoes cross the bar lines, with a different spacing on each side.
    func chords = share(seq_loop_(2.5, first, second, third, fourth));
    func left = reverb_(.46875, .35, chords);
    func right = reverb_(.625, .3, chords);
    return cli_stereo(argc, argv, left, right);
}
