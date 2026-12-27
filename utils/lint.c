//usr/bin/gcc "$0" -o bin/lint -Wall -Wextra -O3 && ./bin/lint "$@"; exit $?
#include "../src/io/file.h"
#include "./lint/conventions.h"
#include "./shared/devices.h"
#include "./shared/directory.h"
#include "./shared/process.h"

static int run_tidy;
static size_t skipped;

static int check_file(char *path)
{
    if (!is_c_source(path))
    {
        return 0;
    }
    FILE *file = fopen_(path, "r");
    if (!file)
    {
        perror(path);
        return 1;
    }
    Conventions rules = conventions_for(path);
    int found_guard = 0, failed = 0, skip_tidy = 0;
    char line[8192];
    for (int number = 1; fgets(line, sizeof(line), file); number++)
    {
        if (number == 1 && run_tidy)
        {
            skip_tidy = device_flags(path, line, NULL) < 0;
        }
        const char *issue = number == 1 && !valid_binary(path, line) ? "Invalid binary name" : line_issue(&rules, line);
        if (issue)
        {
            fprintf(stderr, "%s:%d: %s: %s", path, number, issue, line);
            failed = 1;
        }
        if (rules.guard[0] && matches_guard(line, rules.guard))
        {
            found_guard = 1;
        }
    }
    if (ferror(file))
    {
        perror(path);
        failed = 1;
    }
    fclose_(file);
    if (rules.guard[0] && !found_guard)
    {
        fprintf(stderr, "%s: Missing include guard %s\n", path, rules.guard);
        failed = 1;
    }
    if (skip_tidy)
    {
        skipped++;
    }
    else if (run_tidy && !failed)
    {
        return process_run("clang-tidy", "--quiet", "--warnings-as-errors=*", path, "--", "-x", "c");
    }
    return failed;
}

int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--no-tidy")))
    {
        fprintf(stderr, "Usage: ./utils/lint.c [--no-tidy]\n");
        return 1;
    }
    if (conventions_init())
    {
        return 1;
    }
    run_tidy = argc == 1;
    int status = for_each_file(".", "", check_file);
    conventions_free();
    if (skipped)
    {
        report_skipped("clang-tidy", skipped);
    }
    return status;
}
