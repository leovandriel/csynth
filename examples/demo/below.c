//usr/bin/gcc "$0" -o bin/below -Wall -Wextra -O3 -lm -lportaudio && ./bin/below "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/play.h"

static func note(func frequency, double length)
{
    return smooth_(length, length - .06, bass_sub(frequency));
}

static func bass_line(void)
{
    // Slide down from A to D before the last chord.
    func slide = add(A1, mul_(D1_ - A1_, smooth_env_(.17, .43)));
    return seq_abs(
        _(0), note(D1, 1.36),
        _(1.875), note(D1, .32),
        _(2.25), note(F1, .65),
        _(3), note(Bb0, 1.97),
        _(5.25), note(C1, .72),
        _(6), note(G1, .58),
        _(6.75), note(G0, 1.24),
        _(8.25), note(Bb0, .61),
        _(9), note(A0, 1.37),
        _(10.875), note(slide, 1.06),
        _(12), note(D1, 2.65));
}

static func chord(func a, func b, func c)
{
    return add(piano_electric_touch_(a, .44), delay_(.04, piano_electric_touch_(b, .46)),
               delay_(.065, piano_electric_touch_(c, .49)));
}

static func piano(void)
{
    func keys = add(chord(F3, C4, E4), delay_(3, chord(A3, C4, D4)),
                    delay_(6, chord(Bb3, D4, F4)), delay_(9, chord(G3, Cs4, E4)),
                    delay_(12, chord(F3, A3, E4)));
    func notes = add(delay_(1.125, piano_electric(A4)), delay_(2.625, piano_electric(F4)),
                     delay_(4.875, piano_electric(E4)), delay_(5.25, piano_electric(G4)),
                     delay_(7.875, piano_electric(A4)), delay_(8.625, piano_electric(F4)),
                     delay_(10.5, piano_electric(D4)), delay_(10.875, piano_electric(Cs4)),
                     delay_(12.375, piano_electric(D5)));
    return smooth_(15, 13.35, add(keys, mul_(.64, notes)));
}

static func pulse(void)
{
    // Sixteenth notes at 80 bpm.
    func tick = decay_(.022, hpf_(6500, white()));
    func rim = add(decay_(.018, sine_(478)), decay_(.009, sine_(917)), decay_(.058, bandpass_(2300, .85, white())));
    func offbeats = pattern_("  .   .   .   . ", .1875, 0, tick);
    func extra = pattern_("     .     . . .", .1875, 0, tick);
    func beat = add(mul_(.23, offbeats), mul_(.11, extra), delay_(1.5, mul_(.21, rim)));
    return smooth_(12, 11.94, loop_(3, beat));
}

static func channel(func keys, func drums, func bass, bool right)
{
    // Keep the bass dry and centered.
    func room_sound = convolve(SAMPLE_RATE / 2, room(right), add(keys, drums));
    return add(mul_(.39, room_sound), mul_(.95, bass));
}

int main(void)
{
    func keys = piano();
    func drums = pulse();
    func bass = bass_line();
    return play_time_stereo(15, channel(keys, drums, bass, false), channel(keys, drums, bass, true));
}
