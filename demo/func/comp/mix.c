//usr/bin/gcc "$0" -o bin/mix -Wall -Wextra -O3 -lm -lportaudio && ./bin/mix "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Let the same three notes ring together, first evenly and then with a pause.
    func low = piano_electric(D3);
    func mid = piano_electric(A3);
    func high = piano_electric(E4);
    func even = mix_fix_(.18, low, mid, high);
    func loose = mix_abs(ZERO, low, _(.12), mid, _(.65), high);
    return play_time(6, mul_(.5, seq_fix_(3, even, loose)));
}
