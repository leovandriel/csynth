#include "../../src/ui/display.h"
#include "../util/test.h"

void test_display(void)
{
    assert_long_equal(display_label("gain"), csErrorNone);
    assert_long_equal(display_keyboard_('a'), csErrorNone);
    DisplayElement *key = display_global.element_list;
    DisplayElement *gain = key->next;

    double level = .75;
    StateEvent event = {.key_type = StateEventKeyTypeLabel, .key = "other", .value_type = StateEventValueTypeDouble, .value = &level};
    display_handle_event(&event, NULL);
    assert(!display_global.needs_render);
    event.key = "gain";
    display_handle_event(&event, NULL);
    assert(display_global.needs_render);
    assert_double_equal(gain->double_value, .75);
    assert_long_equal(key->value_type, StateEventValueTypeNone);

    ControlEventKey control = {.type = ControlEventTypeKeyboard, .keyboard = 'a'};
    int value = 3;
    event = (StateEvent){.key_type = StateEventKeyTypeControl, .key = &control, .value_type = StateEventValueTypeInt, .value = &value};
    display_handle_event(&event, NULL);
    assert_long_equal(key->int_value, 3);
    event.value_type = StateEventValueTypeSelected;
    bool selected = true;
    event.value = &selected;
    display_handle_event(&event, NULL);
    assert(key->selected);
    assert_long_equal(key->int_value, 3);
    assert(!gain->selected);
    event.value_type = StateEventValueTypeTrigger;
    display_handle_event(&event, NULL);
    assert_long_equal(key->int_value, 1);
    selected = false;
    display_handle_event(&event, NULL);
    assert_long_equal(key->int_value, 0);

    assert_long_equal(display_midi(1, 70, "knob"), csErrorNone);
    DisplayElement *knob = display_global.element_list;
    control = (ControlEventKey){.type = ControlEventTypeMidi, .midi = {.type = MidiTypeNoteOn, .channel = 0, .data1 = 70}};
    event.value_type = StateEventValueTypeDouble;
    event.value = &level;
    display_handle_event(&event, NULL);
    assert_long_equal(knob->value_type, StateEventValueTypeNone);
    control.midi.type = MidiTypeController;
    display_handle_event(&event, NULL);
    assert_double_equal(knob->double_value, level);
    display_free();
    assert_null(display_global.element_list);
}
