//usr/bin/gcc "$0" -o bin/breakbeat -Wall -Wextra -O3 -lm -lportaudio && ./bin/breakbeat "$@"; exit $?
#include "./breakbeat.h"
#include "../../src/io/writer.h"
#include "../../src/run/play.h"

int main(int argc, char **argv)
{
    // Bring in the Reese halfway through the break.
    func bass = add(mul_(.55, bass_line(false)), mul_(.32, smooth_(3 * BAR, 5 * BAR, bass_line(true))));
    func left = add(drums(false), bass);
    func right = add(drums(true), bass);
    if (argc == 2 && !strcmp(argv[1], "--wav"))
    {
        return write_stereo(PHRASE, "output/breakbeat.wav", mul_(.5, left), mul_(.5, right));
    }
    return play_time_stereo(PHRASE, left, right);
}
