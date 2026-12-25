//usr/bin/gcc "$0" -o bin/fingerstyle -Wall -Wextra -O3 -lm -lportaudio && ./bin/fingerstyle "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Keep the touch the same and move closer to the bridge with each note.
    func mellow = bass_fingerstyle(D2);
    func middle = bass_fingerstyle_at_(D2, .7, .24);
    func bright = bass_fingerstyle_at_(D2, .7, .13);
    return play_time(7, add(mellow, delay_(2, middle), delay_(4, bright)));
}
