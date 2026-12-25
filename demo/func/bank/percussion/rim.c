//usr/bin/gcc "$0" -o bin/rim -Wall -Wextra -O3 -lm -lportaudio && ./bin/rim "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    return play(loop_(2, accents_("  3  8    3 7  4", .125, rim_touch)));
}
