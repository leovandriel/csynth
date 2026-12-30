#ifndef CSYNTH_SHARED_FLAGS_H
#define CSYNTH_SHARED_FLAGS_H

#include <stdbool.h>
#include <string.h>

static int has_flag(char *const *flags, const char *arg)
{
    for (; *flags; flags++)
    {
        if (!strcmp(*flags, arg))
        {
            return 1;
        }
    }
    return 0;
}

// Reload borrows flags from arbitrary songs. A build check must account
// for every option, without running shell code or reusing the output path.
// Return the first unsupported argument or an error message on failure.
static const char *compile_flags(char *line, char *const *extra, char **flags, size_t capacity, bool strict)
{
    size_t count = 0;
    char *end = strstr(line, "&&");
    const char launch[] = "//usr/bin/gcc \"$0\" ";
    if (strict && (!end || strncmp(line, launch, sizeof(launch) - 1)))
    {
        return "expected a gcc launch line";
    }
    if (end && !strncmp(line, "//usr/bin/", strlen("//usr/bin/")))
    {
        *end = '\0';
        strtok(line, " \t"); // compiler
        for (char *arg = strtok(NULL, " \t"); arg; arg = strtok(NULL, " \t"))
        {
            if (!strcmp(arg, "-o"))
            {
                char *output = strtok(NULL, " \t");
                if (strict && (!output || output[0] == '-'))
                {
                    return "missing output path";
                }
                continue;
            }
            // compile_c supplies the source and both warning flags.
            if (!strcmp(arg, "\"$0\"") || !strcmp(arg, "-Wall") || !strcmp(arg, "-Wextra") || has_flag(extra, arg))
            {
                continue;
            }
            if (arg[0] != '-' || !arg[1] || !arg[2] || (!strchr("lLIDUO", arg[1]) && strncmp(arg, "-std=", 5)))
            {
                if (strict)
                {
                    return arg;
                }
                continue;
            }
            if (count + 1 >= capacity)
            {
                return "too many compiler flags";
            }
            flags[count++] = arg;
        }
    }
    for (; *extra; extra++)
    {
        if (count + 1 >= capacity)
        {
            return "too many compiler flags";
        }
        flags[count++] = *extra;
    }
    flags[count] = NULL;
    return NULL;
}

#endif // CSYNTH_SHARED_FLAGS_H
