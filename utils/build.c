//usr/bin/gcc "$0" -o bin/build -Wall -Wextra -O3 && ./bin/build "$@"; exit $?
#include "../src/io/file.h"
#include "./shared/compile.h"
#include "./shared/devices.h"
#include "./shared/flags.h"

static size_t built, skipped;

static int build(char *path, char *line)
{
    int unavailable = device_flags(path, line, NULL) < 0;
    static char *const extra[] = {"-Werror", NULL};
    char *flags[128];
    const char *issue = compile_flags(line, extra, flags, sizeof(flags) / sizeof(*flags), true);
    if (issue)
    {
        fprintf(stderr, "Invalid build flags for %s: %s\n", path, issue);
        return 1;
    }
    if (unavailable)
    {
        skipped++;
        return 0;
    }
    int result = compile_c(path, "/dev/null", flags);
    if (result)
    {
        fprintf(stderr, "Build failed: %s\n", path);
        return result;
    }
    built++;
    putchar('.');
    fflush(stdout);
    return 0;
}

static int build_file(char *path)
{
    FILE *file = fopen_(path, "r");
    if (!file)
    {
        perror(path);
        return 1;
    }
    char line[4096] = {0};
    int valid = fgets(line, sizeof(line), file) && strstr(line, "&&");
    fclose_(file);
    if (!valid)
    {
        fprintf(stderr, "Missing compile command: %s\n", path);
        return 1;
    }
    // Always check the plain build. Check optional launch flags separately,
    // without running the shell expression or the resulting program.
    char *optional = strstr(line, "$(");
    if (!optional)
    {
        return build(path, line);
    }
    char *echo = strstr(optional, "&& echo ");
    char *end = echo ? strchr(echo, ')') : NULL;
    if (!end)
    {
        fprintf(stderr, "Unknown optional flags: %s\n", path);
        return 1;
    }
    char plain[sizeof(line)];
    snprintf(plain, sizeof(plain), "%.*s%s", (int)(optional - line), line, end + 1);
    int result = build(path, plain);
    if (result)
    {
        return result;
    }
    *end = ' ';
    memmove(optional, echo + 8, strlen(echo + 8) + 1);
    return build(path, line);
}

int main(void)
{
    if (for_each_file("./demo", ".c", build_file) || for_each_file("./utils", ".c", build_file))
    {
        return 1;
    }
    if (skipped)
    {
        report_skipped("Build", skipped);
    }
    printf("\r\e[K%zu builds passed\n", built);
    return !built;
}
