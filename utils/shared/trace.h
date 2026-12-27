#ifndef CSYNTH_SHARED_TRACE_H
#define CSYNTH_SHARED_TRACE_H

// Injected into each test and leak example. Check after main returns, even
// when the program doesn't call cleanup_all or owns a stream across cleanup.
#ifndef ALLOC_TRACE
#define ALLOC_TRACE
#endif
#ifndef FILE_TRACE
#define FILE_TRACE
#endif
#include "../../src/io/file.h"
#include "../../src/mem/alloc.h"

__attribute__((destructor)) static void check_leaks(void)
{
    if (!alloc_list_is_empty() || !file_list_is_empty())
    {
        alloc_list_dump();
        file_list_dump();
        fflush(stderr);
        _Exit(EXIT_FAILURE);
    }
}

#endif // CSYNTH_SHARED_TRACE_H
