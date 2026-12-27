//usr/bin/gcc "$0" -o bin/window_seat -Wall -Wextra -O3 -lm -lportaudio $(command -v sdl2-config >/dev/null && echo -DCSYNTH_CLI_VIZ -lSDL2) && ./bin/window_seat "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/cli.h"

static func note(double time, func pitch, double touch)
{
    return delay_(time, piano_electric_touch_(pitch, touch));
}

// Roll each chord up from the bass and let the notes ring into the next one.
static func chord(func bass, func low, func mid, func high)
{
    return add(note(0, bass, .78), note(.03, low, .56),
               note(.05, mid, .62), note(.09, high, .7));
}

int main(int argc, char **argv)
{
    func chords = mix_fix_(2.4,
                           chord(D2, Fs3, Cs4, E4),
                           chord(B2, D3, A3, Cs4),
                           chord(E2, G3, D4, Fs4),
                           chord(A2, G3, Cs4, Fs4),
                           chord(D2, Fs3, B3, E4));

    func melody = add(
        note(1.2, A4, .92), note(1.8, Fs4, .58), note(2.1, E4, .67),
        note(2.5, D4, .76), note(3.9, Fs4, .53), note(4.2, A4, .72),
        note(5.4, B4, .95), note(6.3, A4, .66), note(6.6, G4, .54),
        note(7.8, E4, .74), note(8.7, Cs4, .48), note(9, E4, .6),
        note(9.7, Fs4, .84), note(10.8, A4, .52), note(11.4, E5, .4));

    func tremolo = add_(.9, mul_(.05, sine_(4.2)));
    func keys = mul(tremolo, add(chords, melody));
    return cli_time(argc, argv, 16, mul_(.55, fade_out_(16, 2, keys)));
}
