//usr/bin/gcc "$0" -o bin/kick_soft -Wall -Wextra -O3 -lm -lportaudio && ./bin/kick_soft "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // A firmer strike also starts higher in pitch.
    func light = kick_soft_touch_(.4);
    func medium = kick_soft();
    func firm = kick_soft_touch_(1);
    return play(seq_loop_(.6, light, medium, firm, medium));
}
