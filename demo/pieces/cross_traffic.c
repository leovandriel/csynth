//usr/bin/gcc "$0" -o bin/cross_traffic -Wall -Wextra -O3 -lm -lportaudio $(command -v sdl2-config >/dev/null && echo -DCSYNTH_CLI_VIZ -lSDL2) && ./bin/cross_traffic "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/cli.h"

// Each character is a sixteenth note at 120 bpm.
static func bar(const char *steps, func sound)
{
    return pattern_(steps, .125, 0, sound);
}

int main(int argc, char **argv)
{
    func kick = loop_(2, bar(".     . .  .    ", bdrum()));
    func backbeat = loop_(2, bar("    .       .  .", snare_crisp()));

    // Soften every other offbeat and add a little pickup every fourth bar.
    func steady = bar("  .   .   .   . ", hihat());
    func fill = bar("  .   .   .  ...", hihat());
    func accents = seq_loop_(.5, _(1), _(.65));
    func hats = mul(accents, loop_(2, cycle(steady, steady, steady, fill)));

    // Space changes the bass line. Keys 1–4 toggle the individual parts.
    Keys keys = {0};
    func notes = pick(presses(&keys, ' '), seq_loop_(.5, D2, F2, A2, C3), seq_loop_(.5, D2, C3, Bb2, G2));
    func pulse = loop_(2, bar(".  .  . . .   . ", decay_env_(.1)));
    func bass = mul(pulse, triangle(notes));
    func kit = add(
        mute(&keys, '1', kick),
        mute(&keys, '2', backbeat),
        mute(&keys, '3', hats));
    func mix = add(mul_(.55, kit), mul_(.4, mute(&keys, '4', bass)));
    return cli_keyboard(argc, argv, &keys, mix);
}
