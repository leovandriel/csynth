#include "../../../src/func/control/midi_value.h"
#include "../../util/test.h"

void test_midi_value(void)
{
    Midi m = {0};
    Gen *gen = gen_create(midi_value_create(&m, 70));
    m.cc[71] = 1;
    assert_double_equal(gen_eval(gen, NULL), 0);
    m.cc[70] = .5;
    assert_double_equal(gen_eval(gen, NULL), .5);
    m.cc[70] = 1;
    assert_double_equal(gen_eval(gen, NULL), 1);
    gen_free(gen);
    logger_set_level(LoggerLevelMute);
    assert_null(midi_value_create(&m, 128));
    assert_null(midi_value_create(NULL, 0));
    func_free();
}
