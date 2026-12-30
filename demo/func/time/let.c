//usr/bin/gcc "$0" -o bin/let -Wall -Wextra -O3 -lm -lportaudio && ./bin/let "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Each note plays one string. Mix the clean and distorted samples.
    func string = karplus_strong_(A3, .6);
    func note = let(string, lerp(string, distortion_(2, string), _(.4)));
    func chord = add(note, pitch_(1.25, note), pitch_(1.5, note));
    return play_time(3, mul_(.15, loop_(1, chord)));
}
