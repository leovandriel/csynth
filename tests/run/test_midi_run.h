// Install the Pm_Read mock before midi_run.h pulls in midi.h.
#include "../ui/test_midi.h"

#include "../../src/run/midi_run.h"

void test_midi_run(void)
{
    RunLoop loop = midi_run();
    control_queue_start();
    assert_long_equal(loop.tick(loop.context).run, csContinue);
    assert_double_equal(midi_state_get(MidiTypeNoteOn, 2, 64), 0);
    control_queue_drain();
    assert_double_equal(midi_state_get(MidiTypeNoteOn, 2, 64), 90.0 / 127);
    control_queue_stop();
    run_loop_free(1, &loop, 0);
}
