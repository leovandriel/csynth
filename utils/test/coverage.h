#ifndef CSYNTH_TEST_COVERAGE_H
#define CSYNTH_TEST_COVERAGE_H

#include "../../src/io/file.h"
#include "../shared/process.h"

// Each test is a separate executable. List only the objects and profiles
// from this run, even if the last run included more optional libraries.
static int coverage_list(const char *path, int count, int objects)
{
    FILE *file = fopen_(path, "w");
    if (!file)
    {
        perror(path);
        return 1;
    }
    for (int i = 0; i < count; i++)
    {
        fprintf(file, "%sbin/coverage-%d%s\n", objects && i ? "-object=" : "", i, objects ? "" : ".profraw");
    }
    int failed = ferror(file);
    return fclose_(file) || failed;
}

static int coverage_report(int count)
{
    if (coverage_list("bin/coverage-objects", count, 1) || coverage_list("bin/coverage-profiles", count, 0))
    {
        return 1;
    }
#ifdef __APPLE__
#define LLVM_TOOL(name) "xcrun", name
#else
#define LLVM_TOOL(name) name
#endif
    return process_run(LLVM_TOOL("llvm-profdata"), "merge", "-sparse", "-f", "bin/coverage-profiles", "-o", "bin/tests.profdata") ||
           process_run(LLVM_TOOL("llvm-cov"), "report", "@bin/coverage-objects", "-instr-profile=bin/tests.profdata", "src");
}

#endif // CSYNTH_TEST_COVERAGE_H
