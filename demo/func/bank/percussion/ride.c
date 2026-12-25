//usr/bin/gcc "$0" -o bin/ride -Wall -Wextra -O3 -lm -lportaudio && ./bin/ride "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    return play(loop_(2, accents_("7 4   5 6 4   5 ", .125, ride_touch)));
}
