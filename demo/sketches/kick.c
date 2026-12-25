//usr/bin/gcc "$0" -o bin/kick -Wall -Wextra -O3 -lm -lportaudio && ./bin/kick "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/play.h"

int main(void)
{
    // Two bars at 100 bpm. Each character is a sixteenth note.
    func strong = pattern_(".               .       .       ", .15, 0, kick_soft_touch_(.96));
    func soft = pattern_("      .   .                  .  ", .15, 0, kick_soft_touch_(.62));
    return play(loop_(4.8, add(strong, soft)));
}
