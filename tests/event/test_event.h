#include "../../src/event/event.h"
#include "../util/test.h"

static void test_event_count(EventType type, const void *event, void *context)
{
    assert_long_equal(type, EventTypeControl);
    *(int *)context += *(const int *)event;
}

void test_event(void)
{
    int first = 0, second = 0, value = 3;
    const void *handler = event_add_handler(test_event_count, &first);
    event_add_handler(test_event_count, &second);
    assert_long_equal(event_list_size(), 2);
    event_broadcast(EventTypeControl, &value);
    assert_long_equal(event_remove_handler(handler), csErrorNone);
    event_broadcast(EventTypeControl, &value);
    assert_long_equal(first, 3);
    assert_long_equal(second, 6);
    event_free();
    assert_long_equal(event_list_size(), 0);
}
