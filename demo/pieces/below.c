//usr/bin/gcc "$0" -o bin/below -Wall -Wextra -O3 -lm -lportaudio $(command -v sdl2-config >/dev/null && echo -DCSYNTH_CLI_VIZ -lSDL2) && ./bin/below "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/cli.h"

static func note(func frequency, double length)
{
    return fade_out_(length, .06, bass_sub(frequency));
}

static func bass_line(void)
{
    // Slide down from A to D before the last chord.
    func slide = glide_(.17, .43, A1, D1);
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
    return mix_abs(
        ZERO, piano_electric_touch_(a, .44),
        _(.04), piano_electric_touch_(b, .46),
        _(.065), piano_electric_touch_(c, .49));
}

static func piano(void)
{
    func keys = mix_fix_(3,
                         chord(F3, C4, E4), chord(A3, C4, D4), chord(Bb3, D4, F4),
                         chord(G3, Cs4, E4), chord(F3, A3, E4));
    func notes = mix_abs(
        _(1.125), piano_electric(A4),
        _(2.625), piano_electric(F4),
        _(4.875), piano_electric(E4),
        _(5.25), piano_electric(G4),
        _(7.875), piano_electric(A4),
        _(8.625), piano_electric(F4),
        _(10.5), piano_electric(D4),
        _(10.875), piano_electric(Cs4),
        _(12.375), piano_electric(D5));
    return fade_out_(15, 1.65, add(keys, mul_(.64, notes)));
}

static func pulse(void)
{
    // Sixteenth notes at 80 bpm.
    func tick = decay_(.022, hpf_(6500, white()));
    func offbeats = pattern_("  .   .   .   . ", .1875, 0, tick);
    func extra = pattern_("     .     . . .", .1875, 0, tick);
    func beat = add(mul_(.23, offbeats), mul_(.11, extra), delay_(1.5, rim()));
    return fade_out_(12, .06, loop_(3, beat));
}

static func channel(func keys, func drums, func bass, bool right)
{
    // Keep the bass dry and centered.
    func room_sound = in_room(right, add(keys, drums));
    return add(mul_(.39, room_sound), mul_(.95, bass));
}

int main(int argc, char **argv)
{
    func keys = piano();
    func drums = pulse();
    func bass = bass_line();
    return cli_time_stereo(argc, argv, 15, channel(keys, drums, bass, false), channel(keys, drums, bass, true));
}
