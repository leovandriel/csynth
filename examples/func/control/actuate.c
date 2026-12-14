//usr/bin/gcc "$0" -o bin/actuate -Wall -Wextra -O3 -lm -lportaudio && ./bin/actuate "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // A virtual space bar strikes the bell twice per bar.
    func taps = loop_(2, add(actuate(' '), delay_(.75, actuate(' '))));
    func bell = trigger(' ', decay_(.35, sine(A4)));
    return play(mul_(.4, add(taps, bell)));
}
