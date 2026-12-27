//usr/bin/gcc "$0" -o bin/guitar_cabinet -Wall -Wextra -O3 -lm -lportaudio && ./bin/guitar_cabinet "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Play the same phrase straight out of the drive and through the speaker.
    func bend = glide_(.23, .55, D4, E4);
    func drive = distortion_(3, electric_string_at_(bend, .07, .09));
    func chord = guitar_power_chord_(A2, 1.5, .6);
    func phrase = fade_out_(3, .55, mix_abs(ZERO, chord, _(.75), drive));
    return play_time(6, seq_fix_(3, mul_(.65, phrase), mul_(.8, guitar_cabinet(phrase))));
}
