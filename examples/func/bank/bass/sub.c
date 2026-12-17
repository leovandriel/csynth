//usr/bin/gcc "$0" -o bin/sub -Wall -Wextra -O3 -lm -lportaudio && ./bin/sub "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Keep the pitch fixed and listen for the harmonics above the low D.
    func pure = bass_sub_color_(D1, 0);
    func warm = bass_sub(D1);
    func rich = bass_sub_color_(D1, 1.3);
    return play_time(8, add(pure, delay_(2.5, warm), delay_(5, rich)));
}
