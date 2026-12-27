//usr/bin/gcc "$0" -o bin/undertow_dive -Wall -Wextra -O3 -lm -lportaudio $(command -v sdl2-config >/dev/null && echo -DCSYNTH_CLI_VIZ -lSDL2) && ./bin/undertow_dive "$@"; exit $?
#include "../../src/run/cli.h"
#include "./undertow.h"

int main(int argc, char **argv)
{
    Cli options;
    csError error = cli_parse(argc, argv, &options);
    if (error || options.help)
        return error;

    fprintf(stderr, "Rendering Undertow Dive...\n");
    return cli_pcm(&options, render_dive());
}
