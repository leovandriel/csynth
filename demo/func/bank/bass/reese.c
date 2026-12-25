//usr/bin/gcc "$0" -o bin/reese -Wall -Wextra -O3 -lm -lportaudio && ./bin/reese "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    func cutoff = kr_range_(190, 1650, sine_(.25));
    func note = bass_reese(F2, cutoff);
    return play_time(8, rounded_(0, .02, 7.6, 8, note));
}
