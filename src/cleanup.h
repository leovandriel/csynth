#ifndef CSYNTH_CLEANUP_H
#define CSYNTH_CLEANUP_H

#include "./core/func.h"
#include "./io/file.h"

/**
 * @brief Cleanup allocations and resources.
 */
void cleanup_all(void)
{
    func_free();
    // A caller can still own resources here, such as the stream passed to a writer.
#ifndef TRACE_AT_EXIT
#ifdef ALLOC_TRACE
    if (!alloc_list_is_empty())
    {
        log_error("Memory leak detected");
        alloc_list_dump();
        alloc_list_clear();
    }
#endif
#ifdef FILE_TRACE
    if (!file_list_is_empty())
    {
        log_error("Open file detected");
        file_list_dump();
        file_list_clear();
    }
#endif
#endif
}

#endif // CSYNTH_CLEANUP_H
