//usr/bin/gcc "$0" -o bin/test -Wall -Wextra -O3 && ./bin/test "$@"; exit $?

#ifdef CSYNTH_TEST
// Each isolated test compiles this same main with its header supplied by -include.
int main(void)
{
    CSYNTH_TEST();
    alloc_list_dump();
    assert(alloc_list_is_empty());
    return 0;
}
#else

#include "../src/io/file.h"
#include "./shared/compile.h"
#include "./shared/devices.h"

static int tests_run;
static size_t skipped;

static int run_test(char *path)
{
    const char *name = file_name(path);
    char define[PATH_MAX];
    snprintf(define, sizeof(define), "-DCSYNTH_TEST=%.*s", (int)strlen(name) - 2, name);
    char *sanitize = getenv("SANITIZE");
    char *flags[6 + DEVICE_COUNT + 5] = {"-include", path, define, "-DALLOC_TRACE", "-DFILE_TRACE", "-lm"};
    int libraries = device_flags(path, NULL, flags + 6);
    if (libraries < 0)
    {
        skipped++;
        return 0;
    }
    if (sanitize && !strcmp(sanitize, "1"))
    {
        size_t i = 6 + libraries;
        flags[i++] = "-g";
        flags[i++] = "-fsanitize=address,undefined";
        flags[i++] = "-fno-sanitize-recover=all";
        flags[i] = "-fno-omit-frame-pointer";
    }
    int status = compile_c("utils/test.c", "bin/test-case", flags);
    if (!status)
    {
        status = process_run("./bin/test-case");
    }
    if (status)
    {
        fprintf(stderr, "\nFailed: %s\n", path);
        return status;
    }
    tests_run++;
    putchar('.');
    fflush(stdout);
    return 0;
}

static int check_source(char *path)
{
    if (!strcmp(path, "src/func/all.h"))
    {
        return 0;
    }
    const char *relative = path + strlen("src/");
    const char *name = file_name(relative);
    char test_path[PATH_MAX + 16];
    snprintf(test_path, sizeof(test_path), "tests/%.*stest_%s", (int)(name - relative), relative, name);
    if (access(test_path, F_OK))
    {
        fprintf(stderr, "\nTest missing: %s (because %s)\n", test_path, path);
        return 1;
    }
    if (strncmp(relative, "func/", 5))
    {
        return 0;
    }
    char example[PATH_MAX + 16];
    snprintf(example, sizeof(example), "examples/%.*s.c", (int)strlen(relative) - 2, relative);
    if (access(example, F_OK))
    {
        fprintf(stderr, "\nExample missing: %s (because %s)\n", example, path);
        return 1;
    }
    FILE *all = fopen_("src/func/all.h", "r");
    if (!all)
    {
        perror("src/func/all.h");
        return 1;
    }
    char include[PATH_MAX + 16], line[sizeof(include)];
    snprintf(include, sizeof(include), "#include \"./%s\"", relative + 5);
    while (fgets(line, sizeof(line), all))
    {
        if (!strncmp(line, include, strlen(include)))
        {
            fclose_(all);
            return 0;
        }
    }
    fclose_(all);
    fprintf(stderr, "\nInclude missing in all.h: %s\n", include);
    return 1;
}

int main(int argc, char **argv)
{
    if (argc > 2)
    {
        fprintf(stderr, "Usage: ./utils/test.c [pattern]\n");
        return 1;
    }
    int status = for_each_match("./tests", ".h", argc == 2 ? argv[1] : "", run_test);
    if (status)
    {
        return status;
    }
    if (skipped)
    {
        report_skipped("Tests", skipped);
        if (!tests_run)
        {
            return 0;
        }
    }
    if (!tests_run)
    {
        fprintf(stderr, "No tests found for pattern: %s\n", argc == 2 ? argv[1] : "");
        return 1;
    }
    if (argc == 1 && for_each_file("src", ".h", check_source))
    {
        return 1;
    }
    printf("\r\e[K%d tests passed\n", tests_run);
    return 0;
}
#endif
