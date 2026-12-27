//usr/bin/gcc "$0" -o bin/test -Wall -Wextra -O3 && ./bin/test "$@"; exit $?

#ifdef CSYNTH_TEST
#include "./shared/trace.h"
// Each isolated test compiles this same main with its header supplied by -include.
int main(void)
{
    CSYNTH_TEST();
    return 0;
}
#else

#include "../src/io/file.h"
#include "./shared/compile.h"
#include "./shared/devices.h"
#include "./test/coverage.h"

static int coverage;
static int tests_run;
static size_t skipped;

static int run_test(char *path)
{
    const char *name = file_name(path);
    char define[PATH_MAX];
    snprintf(define, sizeof(define), "-DCSYNTH_TEST=%.*s", (int)strlen(name) - 2, name);
    char *sanitize = getenv("SANITIZE");
    char *flags[32] = {"-include", path, define, "-DALLOC_TRACE", "-DFILE_TRACE", "-DTRACE_AT_EXIT", "-Werror", "-lm"};
    size_t i = 8;
    int libraries = device_flags(path, NULL, flags + i);
    if (libraries < 0)
    {
        skipped++;
        return 0;
    }
    i += (size_t)libraries;
    if (sanitize && (!strcmp(sanitize, "1") || !strcmp(sanitize, "undefined")))
    {
        flags[i++] = "-g";
        flags[i++] = !strcmp(sanitize, "1") ? "-fsanitize=address,undefined" : "-fsanitize=undefined";
        flags[i++] = "-fno-sanitize-recover=all";
        flags[i++] = "-fno-omit-frame-pointer";
    }
    char program[64] = "bin/test-case", profile[128];
    if (coverage)
    {
        snprintf(program, sizeof(program), "bin/coverage-%d", tests_run);
        snprintf(profile, sizeof(profile), "-fprofile-instr-generate=%s.profraw", program);
        flags[i++] = profile;
        flags[i++] = "-fcoverage-mapping";
        // Keep the coverage maps of inline functions consistent across tests.
        flags[i++] = "-femit-all-decls";
    }
    int status = process_wait(compile_start_with(coverage ? "clang" : "gcc", "utils/test.c", program, flags));
    if (!status)
    {
        status = process_run(program);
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
    snprintf(example, sizeof(example), "demo/%.*s.c", (int)strlen(relative) - 2, relative);
    if (access(example, F_OK))
    {
        fprintf(stderr, "\nExample missing: %s (because %s)\n", example, path);
        return 1;
    }
    // -MP gives each included header a target of its own. Different
    // relative paths can refer to the same file through category headers.
    FILE *deps = fopen_("bin/test-headers.d", "r");
    if (!deps)
    {
        perror("bin/test-headers.d");
        return 1;
    }
    char line[PATH_MAX + 16], target[PATH_MAX], included[PATH_MAX];
    while (fgets(line, sizeof(line), deps))
    {
        char *colon = strchr(line, ':');
        if (!colon)
        {
            continue;
        }
        *colon = '\0';
        if (!strcmp(file_name(line), name) && realpath(line, included) && realpath(path, target) && !strcmp(included, target))
        {
            fclose_(deps);
            return 0;
        }
    }
    fclose_(deps);
    fprintf(stderr, "\nHeader missing from all.h: %s\n", path);
    return 1;
}

int main(int argc, char **argv)
{
    coverage = argc > 1 && !strcmp(argv[1], "--coverage");
    if (coverage)
    {
        unsetenv("LLVM_PROFILE_FILE");
    }
    if (argc > 2 + coverage)
    {
        fprintf(stderr, "Usage: ./utils/test.c [--coverage] [pattern]\n");
        return 1;
    }
    const char *pattern = argc == 2 + coverage ? argv[1 + coverage] : "";
    int status = for_each_match("./tests", ".h", pattern, run_test);
    if (status)
    {
        return status;
    }
    if (skipped)
    {
        report_skipped("Tests", skipped);
        if (!tests_run)
        {
            return 1;
        }
    }
    if (!tests_run)
    {
        fprintf(stderr, "No tests found for pattern: %s\n", pattern);
        return 1;
    }
    if (argc == 1 + coverage && (process_run("gcc", "-MM", "-MP", "-x", "c", "src/func/all.h", "-MF", "bin/test-headers.d") ||
                                 for_each_file("src", ".h", check_source)))
    {
        return 1;
    }
    printf("\r\e[K%d tests passed\n", tests_run);
    fflush(stdout);
    return coverage ? coverage_report(tests_run) : 0;
}
#endif
