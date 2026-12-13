#include <stdatomic.h>

#include "../../src/util/time.h"
#include "../../src/util/worker.h"
#include "./test.h"

static void test_callback(void *context)
{
    atomic_fetch_add((atomic_int *)context, 1);
}

void test_worker(void)
{
    Worker worker;
    atomic_int calls = 0;
    assert_long_equal(worker_init(&worker), csErrorNone);
    for (int i = 1; i <= 2; i++)
    {
        worker_run(&worker, test_callback, &calls);
        for (int j = 0; j < 1000 && calls < i; j++)
        {
            time_sleep(.001);
        }
        assert_long_equal(calls, i);
    }
    worker_free(&worker);
    assert_long_equal(worker_init(&worker), csErrorNone);
    worker_free(&worker);
}
