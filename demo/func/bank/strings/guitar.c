//usr/bin/gcc "$0" -o bin/guitar -Wall -Wextra -O3 -lm -lportaudio && ./bin/guitar "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Strum the same chord softly, then pick it harder.
    func soft = mix_fix_(.08, guitar_soft_(D3, .5), guitar_soft_(A3, .5), guitar_soft_(Fs4, .5));
    func hard = mix_fix_(.08, guitar_pick(D3), guitar_pick(A3), guitar_pick(Fs4));
    return play_time(5, mul_(.5, seq_fix_(2.5, soft, hard)));
}
