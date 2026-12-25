//usr/bin/gcc "$0" -o bin/kick_punch -Wall -Wextra -O3 -lm -lportaudio && ./bin/kick_punch "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    return play(seq_loop_(.5, kick_punch(), kick_punch_touch_(.4), kick_punch_touch_(1), ZERO));
}
