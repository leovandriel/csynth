//usr/bin/gcc "$0" -o bin/rim -Wall -Wextra -O3 -lm -lportaudio && ./bin/rim "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    func hits = accents_("  3  8    3 7  4", .125, rim_touch);
    func wood = mix_fix_(.25, rim_wood_(518), rim_wood_(436), rim_wood_(391));
    return play(loop_(2, cycle(hits, loop_(1, wood))));
}
