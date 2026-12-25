//usr/bin/gcc "$0" -o bin/lerp -Wall -Wextra -O3 -lm -lportaudio && ./bin/lerp "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Crossfade between two waveforms while the note slides up an octave.
    func pitch = glide_(.5, 2, A3, A4);
    func note = lerp(sine(pitch), triangle(pitch), smooth_env_(1, 3));
    return play_time(4, fade_out_(4, .5, note));
}
