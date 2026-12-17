//usr/bin/gcc "$0" -o bin/percussion -Wall -Wextra -O3 -lm -lportaudio && ./bin/percussion "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    func bar = seq_fix_(.25, bdrum(), hihat(), snare(), hihat(),
                        bdrum(), bdrum(), snare(), hihat());
    return play(loop_(2, bar));
}
