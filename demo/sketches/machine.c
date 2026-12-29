//usr/bin/gcc "$0" -o bin/machine -Wall -Wextra -O3 -lm -lportaudio && ./bin/machine "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/play.h"

int main(void)
{
    Keys keys = {0};
    func triggers = add(
        tap(&keys, 'q', hihat()),
        tap(&keys, 'w', snare()),
        tap(&keys, 'e', bdrum()));
    func patterns = add(
        pattern_("................", .25, .001, actuate(&keys, 'q')),
        pattern_("  .   .   .   . ", .25, .001, actuate(&keys, 'w')),
        pattern_(".    .  .    .  ", .25, .001, actuate(&keys, 'e')));
    func machine = add(triggers, loop_(4, patterns));
    return play(machine);
}
