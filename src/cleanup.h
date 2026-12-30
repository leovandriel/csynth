#ifndef CSYNTH_CLEANUP_H
#define CSYNTH_CLEANUP_H

#include "./core/func.h"
#include "./io/file.h"

/**
 * @brief Release the function graph.
 */
void cleanup_all(void)
{
    func_free();
}

#if defined(ALLOC_TRACE) || defined(FILE_TRACE)
// Caller-owned resources, such as a writer's stream, can outlive the graph.
static void cleanup_check_leaks(void) __attribute__((destructor));
static void cleanup_check_leaks(void)
{
    int leaked = 0;
#ifdef ALLOC_TRACE
    alloc_list_dump();
    leaked |= !alloc_list_is_empty();
#endif
#ifdef FILE_TRACE
    file_list_dump();
    leaked |= !file_list_is_empty();
#endif
    if (leaked)
    {
        fflush(stderr);
        _Exit(EXIT_FAILURE);
    }
}
#endif

#endif // CSYNTH_CLEANUP_H
