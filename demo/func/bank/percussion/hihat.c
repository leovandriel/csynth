//usr/bin/gcc "$0" -o bin/hihat -Wall -Wextra -O3 -lm -lportaudio && ./bin/hihat "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Close the pedal on the downbeat.
    func short_hit = hihat_closed();
    return play(seq_loop_(.2, short_hit, hihat_closed_touch_(.38), short_hit, hihat_open()));
}
