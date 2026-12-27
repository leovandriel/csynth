//usr/bin/gcc "$0" -o bin/bench -Wall -Wextra -O3 && ./bin/bench "$@"; exit $?
#include <time.h>

#include "./shared/compile.h"

static double now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

int main(void)
{
    char *pieces[] = {"demo/pieces/night_train.c", "demo/pieces/below.c", "demo/pieces/afterburn.c", NULL};
    char *flags[] = {"-O3", "-lm", "-lportaudio", NULL};
    for (char **piece = pieces; *piece; piece++)
    {
        if (compile_c(*piece, "bin/bench-piece", flags))
        {
            return 1;
        }
        // Include setup and stereo rendering, excluding compilation and playback.
        double start = now();
        if (process_run("bin/bench-piece", "--duration", "10", "--write", "/dev/null"))
        {
            return 1;
        }
        double elapsed = now() - start;
        printf("%-28s 10s in %.3fs  %.2fx realtime\n", *piece, elapsed, 10 / elapsed);
        fflush(stdout);
    }
    return 0;
}
