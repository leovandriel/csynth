//usr/bin/gcc "$0" -o bin/lag -Wall -Wextra -O3 -lm -lportaudio && ./bin/lag "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // The snare gives a sliding synth line its rhythm. Hear each part, then both.
    func drum = accents_("9  3  7  4  8  5", .125, snare_crisp_touch);
    func pitch = lag_(.035, .12, seq_fix_(.5, D3, F3, A3, G3));
    func level = follow_(.002, .11, drum);
    func synth = fade_out_(2, .045, mul(_(2), level, triangle(pitch)));
    return play_time(6, seq_fix_(2, drum, synth, add(drum, synth)));
}
