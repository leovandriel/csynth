//usr/bin/gcc "$0" -o bin/leak -Wall -Wextra -O3 && ./bin/leak "$@"; exit $?
#include "../src/io/file.h"
#include "./shared/compile.h"

static int examples_run;

static int check_example(char *path)
{
    FILE *file = fopen_(path, "r");
    if (!file)
    {
        perror(path);
        return 1;
    }
    char line[4096];
    int valid = fgets(line, sizeof(line), file) && strstr(line, "&&");
    fclose_(file);
    if (!valid)
    {
        fprintf(stderr, "Missing compile command: %s\n", path);
        return 1;
    }

    // Read only the library flags. Never execute the example's launch line.
    char *flags[32] = {"-O3", "-DALLOC_TRACE", "-DFILE_TRACE", "-include", "src/cleanup.h", "-DAUTO_EXIT=1", "-DLOG_LEVEL=3"};
    size_t count = 7;
    for (char *arg = strtok(line, " \t"); arg && strcmp(arg, "&&"); arg = strtok(NULL, " \t"))
    {
        if (!strncmp(arg, "-l", 2))
        {
            if (count + 1 >= sizeof(flags) / sizeof(*flags))
            {
                fprintf(stderr, "Too many libraries: %s\n", path);
                return 1;
            }
            flags[count++] = arg;
        }
    }
    int status = compile_c(path, "bin/leak-case", flags);
    if (status)
    {
        return status;
    }
    puts(file_name(path));
    fflush(stdout);
    examples_run++;
    return process_run("./bin/leak-case");
}

int main(int argc, char **argv)
{
    if (argc > 2)
    {
        fprintf(stderr, "Usage: ./utils/leak.c [pattern]\n");
        return 1;
    }
    if (!freopen("/dev/null", "r", stdin))
    {
        perror("/dev/null");
        return 1;
    }
    int status = for_each_match("./demo/func", ".c", argc == 2 ? argv[1] : "", check_example);
    if (!status && !examples_run)
    {
        fprintf(stderr, "No examples found for pattern: %s\n", argc == 2 ? argv[1] : "");
        return 1;
    }
    return status;
}
