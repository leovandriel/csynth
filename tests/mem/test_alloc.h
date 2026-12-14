#ifndef ALLOC_TRACE
#define ALLOC_TRACE
#endif

#include <stdlib.h>

// Fail a resize deterministically, even under sanitizers.
static void *test_alloc_fail_resize(void *ptr, size_t size)
{
    (void)ptr;
    (void)size;
    return NULL;
}

static void *(*test_alloc_resize)(void *, size_t) = realloc;
#define realloc test_alloc_resize
#include "../../src/mem/alloc.h"
#undef realloc

#include "../../src/func/gen/const.h"
#include "../util/test.h"

static void test_alloc_realloc(void)
{
    unsigned char *bytes = realloc_(NULL, 16);
    assert_not_null(bytes);
    bytes[0] = 42;
    AllocStat before = alloc_stat();
    test_alloc_resize = test_alloc_fail_resize;
    assert_null(realloc_(bytes, 32));
    test_alloc_resize = realloc;

    assert_long_equal(bytes[0], 42);
    assert_not_null(alloc_list_find(bytes));
    AllocStat failed = alloc_stat();
    assert_long_equal(failed.alloc_size, before.alloc_size);
    assert_long_equal(failed.free_count, before.free_count);
    assert_long_equal(failed.free_size, before.free_size);

    bytes = realloc_(bytes, 32);
    assert_not_null(bytes);
    assert_long_equal(bytes[0], 42);
    assert_long_equal(alloc_list_find(bytes)->size, 32);
    AllocStat resized = alloc_stat();
    assert_long_equal(resized.alloc_count, 1);
    assert_long_equal(resized.free_count, before.free_count + 1);
    assert_long_equal(resized.free_size, before.free_size + 16);
    free_(bytes);
    assert(alloc_list_is_empty());
}

void test_alloc(void)
{
    assert_long_equal(alloc_list_is_empty(), 1);
    const_create(0.0);
    size_t bytes = sizeof(Func) + sizeof(ConstContext);
    assert_long_equal(alloc_size(), bytes);
    AllocStat stat = alloc_stat();
    assert_long_equal(stat.alloc_count, 2);
    assert_long_equal(stat.alloc_size, bytes);
    assert_long_equal(stat.free_count, 0);
    assert_long_equal(stat.free_size, 0);
    func_free();
    assert_long_equal(alloc_size(), 0);
    stat = alloc_stat();
    assert_long_equal(stat.alloc_count, 0);
    assert_long_equal(stat.alloc_size, 0);
    assert_long_equal(stat.free_count, 2);
    assert_long_equal(stat.free_size, bytes);
    assert_long_equal(alloc_list_is_empty(), 1);
    test_alloc_realloc();
}
