#ifndef CSYNTH_RELOAD_FLAGS_H
#define CSYNTH_RELOAD_FLAGS_H

#include <string.h>

static int reload_has_flag(char **flags, const char *arg)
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

// Borrow simple, single-word options from the CSynth launch line.
// Never run shell code or reuse the example's output path.
static int reload_flags(char *line, char **extra, char **flags, size_t capacity)
{
    size_t count = 0;
    char *end = strstr(line, "&&");
    if (end && !strncmp(line, "//usr/bin/", strlen("//usr/bin/")))
    {
        *end = '\0';
        for (char *arg = strtok(line, " \t"); arg; arg = strtok(NULL, " \t"))
        {
            if (!strcmp(arg, "-o"))
            {
                strtok(NULL, " \t");
                continue;
            }
            if (arg[0] != '-' || !arg[1] || !arg[2] ||
                (!strchr("lLIDUO", arg[1]) && strncmp(arg, "-std=", 5)) || reload_has_flag(extra, arg))
            {
                continue;
            }
            if (count + 1 >= capacity)
            {
                return -1;
            }
            flags[count++] = arg;
        }
    }
    for (; *extra; extra++)
    {
        if (count + 1 >= capacity)
        {
            return -1;
        }
        flags[count++] = *extra;
    }
    flags[count] = NULL;
    return 0;
}

#endif // CSYNTH_RELOAD_FLAGS_H
