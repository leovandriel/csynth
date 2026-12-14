#include <stdlib.h>
#include <unistd.h>

#include "../../src/util/watch.h"
#include "./test.h"

void test_watch(void)
{
    char path[] = "output/watch-XXXXXX";
    int file = mkstemp(path);
    assert(file >= 0);
    Watch watch;
    assert_long_equal(watch_init(&watch, path), 0);
    assert_long_equal(watch_poll(&watch), 0);
    assert_long_equal(write(file, "a", 1), 1);
    assert_long_equal(watch_poll(&watch), 1);
    assert_long_equal(watch_poll(&watch), 0);
    close(file);

    // Replace with a same-size file, then keep editing the replacement.
    char temp[] = "output/save-XXXXXX";
    file = mkstemp(temp);
    assert(file >= 0);
    assert_long_equal(write(file, "b", 1), 1);
    assert_long_equal(rename(temp, path), 0);
    assert_long_equal(watch_poll(&watch), 1);
    assert_long_equal(write(file, "c", 1), 1);
    assert_long_equal(watch_poll(&watch), 1);
    close(file);

    assert_long_equal(rename(path, temp), 0);
    assert_long_equal(watch_poll(&watch), 0);
    assert_long_equal(rename(temp, path), 0);
    assert_long_equal(watch_poll(&watch), 1);
    watch_close(&watch);
    unlink(path);
    assert_long_equal(watch_init(&watch, path), ENOENT);
}
