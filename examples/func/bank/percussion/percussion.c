//usr/bin/gcc "$0" -o bin/percussion -Wall -Wextra -O3 -lm -lportaudio && ./bin/percussion "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Alternate the kick each bar while the hi-hat and snare keep time.
    func kick = cycle(bdrum(), kick_soft());
    func bar = seq_fix_(.25, kick, hihat(), snare(), hihat(),
                        kick, kick, snare(), hihat());
    return play(loop_(2, bar));
}
