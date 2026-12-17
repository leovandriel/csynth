//usr/bin/gcc "$0" -o bin/piano -Wall -Wextra -O3 -lm -lportaudio && ./bin/piano "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Play the same note three ways. Listen to the start of each strike.
    func soft = piano_electric_touch_(E4, .4);
    func medium = piano_electric(E4);
    func hard = piano_electric_touch_(E4, 1);
    return play_time(7, add(soft, delay_(1.5, medium), delay_(3, hard)));
}
