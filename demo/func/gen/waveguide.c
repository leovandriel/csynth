//usr/bin/gcc "$0" -o bin/waveguide -Wall -Wextra -O3 -lm -lportaudio && ./bin/waveguide "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Two plucks on one string. Listen to displacement alone.
    Waveguide wave = {.loss = .8, .damping = 12, .displacement = 1};
    waveguide_excite(&wave, .2, .5);
    waveguide_excite(&wave, .65, -.3);
    func note = waveguide_create(A3, param(EvalParamPitchTick), _(.25), &wave);
    return play_time(4, note);
}
