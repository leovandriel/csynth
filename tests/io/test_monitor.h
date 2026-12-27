#include "../../src/io/monitor.h"
#include "../util/test.h"

void test_monitor(void)
{
    sample_t mono[] = {100, -25};
    MonitorFrame frames[2];
    monitor_write(mono, 2, 1);
    assert(monitor_start());
    assert(!monitor_start());
    assert_long_equal(monitor_read(frames, 2), 0);
    monitor_write(mono, 2, 1);
    assert_long_equal(monitor_read(frames, 1), 1);
    assert_long_equal(frames[0].left, 100);
    assert_long_equal(frames[0].right, 100);

    // Fill through the wrap point. Neither unread frames nor the channel
    // alignment should be lost when the consumer is late.
    sample_t stereo[] = {17, -19};
    for (size_t i = 0; i < MONITOR_CAPACITY; i++)
    {
        monitor_write(stereo, 1, 2);
    }
    assert_long_equal(monitor_read(frames, 2), 2);
    assert_long_equal(frames[0].left, -25);
    assert_long_equal(frames[1].left, 17);
    assert_long_equal(frames[1].right, -19);
    size_t remaining = 0;
    while (monitor_read(frames, 1))
    {
        remaining++;
    }
    assert_long_equal(remaining, MONITOR_CAPACITY - 2);
    monitor_write(mono, 2, 1);
    assert_long_equal(monitor_read(frames, 2), 2);
    assert(frames[0].discontinuity);
    assert(!frames[1].discontinuity);
    monitor_write(mono, 2, 1);
    monitor_stop();
    assert(monitor_start());
    assert_long_equal(monitor_read(frames, 2), 0);
    monitor_stop();
}
