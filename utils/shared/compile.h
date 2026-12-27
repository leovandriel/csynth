#ifndef CSYNTH_SHARED_COMPILE_H
#define CSYNTH_SHARED_COMPILE_H

#include "./directory.h"
#include "./process.h"

static inline pid_t compile_start_with(char *compiler, char *source, char *output, char *const flags[])
{
    size_t count = 0;
    while (flags[count])
    {
        count++;
    }
    char *args[count + 7];
    size_t i = 0;
    args[i++] = compiler;
    args[i++] = "-Wall";
    args[i++] = "-Wextra";
    args[i++] = "-o";
    args[i++] = output;
    args[i++] = source;
    memcpy(args + i, flags, (count + 1) * sizeof(*flags));
    return process_start(args, NULL);
}

static inline pid_t compile_start(char *source, char *output, char *const flags[])
{
    return compile_start_with("gcc", source, output, flags);
}

static inline int compile_c(char *source, char *output, char *const flags[])
{
    return process_wait(compile_start(source, output, flags));
}

#endif // CSYNTH_SHARED_COMPILE_H
