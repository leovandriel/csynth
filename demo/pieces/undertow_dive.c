//usr/bin/gcc "$0" -o bin/undertow_dive -Wall -Wextra -O3 -lm -lportaudio && ./bin/undertow_dive "$@"; exit $?
#include "./undertow.h"

int main(int argc, char **argv)
{
    return perform(argc, argv, "output/undertow_dive.wav", render_dive);
}
