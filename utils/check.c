//usr/bin/gcc "$0" -o bin/check -Wall -Wextra -O3 && ./bin/check "$@"; exit $?
#include "./shared/devices.h"
#include "./shared/process.h"

int main(int argc, char **argv)
{
    int full = argc == 2 && !strcmp(argv[1], "--full");
    if (argc > 1 && !full)
    {
        fprintf(stderr, "Usage: ./utils/check.c [--full]\n");
        return 1;
    }
    if (full)
    {
        for (size_t i = 0; i < DEVICE_COUNT; i++)
        {
            if (!devices[i].available)
            {
                fprintf(stderr, "Full checks require %s headers\n", devices[i].name);
                return 1;
            }
        }
    }
    if (process_run("sh", "utils/lint.c", "--no-tidy") ||
        process_run("sh", "utils/format.c", "--check") ||
        process_run("sh", "utils/test.c"))
    {
        return 1;
    }
    return full && (process_run("sh", "utils/build.c") || process_run("sh", "utils/lint.c"));
}
