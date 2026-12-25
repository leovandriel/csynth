//usr/bin/gcc "$0" -o bin/envelopes -Wall -Wextra -O3 -lm -lportaudio && ./bin/envelopes "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // One envelope bends the pitch, another shapes the volume.
    func sweep = decay_from_env_(.03, 180, 48);
    func kick = decay_(.1, sine(sweep));
    return play(mul_(.7, loop_(.5, kick)));
}
