//usr/bin/gcc "$0" -o bin/resonate -Wall -Wextra -O3 -lm -lportaudio && ./bin/resonate "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Let the same note ring a little longer on each strike.
    func decay = cycle(_(.025), _(.08), _(.16));
    func ring = resonate(A4, decay, impulse_create());

    // Soften the attack after the impulse has excited the filter.
    return play(loop_(.9, mul_(7, smooth_(0, .004, ring))));
}
