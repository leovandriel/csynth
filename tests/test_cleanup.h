#include "../src/cleanup.h"
#include "../src/func/gen/const.h"
#include "./util/test.h"

void test_cleanup(void)
{
    double *sample = malloc_(sizeof(*sample));
    assert_not_null(sample);
    const_create(0);
    cleanup_all();
    assert_long_equal(func_list_size(), 0);
#ifdef ALLOC_TRACE
    assert_not_null(alloc_list_find(sample));
#endif
    free_(sample);
}
