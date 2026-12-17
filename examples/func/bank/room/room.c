//usr/bin/gcc "$0" -o bin/room -Wall -Wextra -O3 -lm -lportaudio && ./bin/room "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

static func channel(func clap, bool right)
{
    // Change the size of the room while keeping the clap the same.
    func response = pitch(cycle(_(2), ONE, _(.5)), room(right));
    return loop_(1.3, convolve(SAMPLE_RATE, response, clap));
}

int main(void)
{
    func clap = decay_(.012, bandpass_(1400, .8, white()));
    return play_stereo(channel(clap, false), channel(clap, true));
}
