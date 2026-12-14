#include "../../src/ui/display_element.h"
#include "../util/test.h"

void test_display_element(void)
{
    DisplayElement element = {.key_type = StateEventKeyTypeLabel, .label = "voices"};
    size_t voices = 5;
    StateEvent event = {.key_type = StateEventKeyTypeLabel, .key = "voices", .value_type = StateEventValueTypeSize, .value = &voices};
    assert(display_element_update(&element, &event));
    assert_long_equal(element.size_value, 5);

    bool selected = true;
    event.value_type = StateEventValueTypeSelected;
    event.value = &selected;
    assert(display_element_update(&element, &event));
    assert(element.selected);
    assert_long_equal(element.value_type, StateEventValueTypeSize);
    assert_long_equal(element.size_value, 5);

    event.value = NULL;
    assert(display_element_update(&element, &event));
    assert(!element.selected);
    event.value_type = StateEventValueTypeNone;
    assert(!display_element_update(&element, &event));
    event.key_type = StateEventKeyTypeControl;
    assert(!display_element_update(&element, &event));
}
