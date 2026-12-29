#include "../../../src/func/control/pad.h"
#include "../../util/test.h"

void test_pad(void)
{
    Midi m = {0};
    Func *age = add_(1, sum(_(1)));
    Gen *drum = gen_create(pad(&m, 2, age));
    assert_not_null(drum);
    assert_double_equal(gen_eval(drum, NULL), 0);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 2, 127});
    assert_double_equal(gen_eval(drum, NULL), 1);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOff, 0, 2, 0});
    assert_double_equal(gen_eval(drum, NULL), 2);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 2, 64});
    assert_double_equal(gen_eval(drum, NULL), 64. / 127);
    gen_reset(drum);
    assert_double_equal(gen_eval(drum, NULL), 0);
    // Several strikes between evaluations give one attack at the latest velocity.
    midi_state_note(&m, 2, .5);
    midi_state_note(&m, 2, .75);
    assert_double_equal(gen_eval(drum, NULL), .75);
    assert_double_equal(gen_eval(drum, NULL), 1.5);
    gen_free(drum);
    func_free();
}
