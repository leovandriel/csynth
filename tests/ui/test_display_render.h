#include "../../src/io/file.h"
#include "../../src/ui/display_render.h"
#include "../util/test.h"

void test_display_render(void)
{
    DisplayElement gain = {.label = "gain", .value_type = StateEventValueTypeDouble, .double_value = .75};
    DisplayElement key = {
        .key_type = StateEventKeyTypeControl,
        .control_key = {.type = ControlEventTypeKeyboard, .keyboard = 'a'},
        .selected = true,
        .value_type = StateEventValueTypeBoolInv,
        .int_value = 0,
        .next = &gain,
    };

    char line[128] = {0};
    FILE *out = fmemopen_(line, sizeof(line), "w");
    assert_not_null(out);
    display_render_list(out, NULL);
    assert_long_equal(ftell(out), 0);
    display_render_list(out, &key);
    assert_long_equal(fclose_(out), 0);
    assert_string_equal(line, "\r\e[K{a}[x]  gain [0.75] ");
}
