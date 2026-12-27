//usr/bin/gcc "$0" -o bin/share -Wall -Wextra -O3 -lm -lportaudio && ./bin/share "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // The right channel joins the melody halfway through each pair of notes.
    func notes = seq_loop_(.25, D4, F4, A4, C5, E5, G5);
    func pluck = decay_(.07, sine(continuous(notes)));
    func melody = share(mul_(.3, loop_(.25, pluck)));
    return play_stereo(melody, seq_loop_(.25, ZERO, melody));
}
