// Install the Pm_Read mock before midi_run.h pulls in midi.h.
#include "../ui/test_midi.h"

#include "../../src/run/midi_run.h"

void test_midi_run(void)
{
    Midi m = {0};
    RunLoop loop = midi([3] = &m);
    assert_long_equal(control_event_count(), 0);
    control_queue_start();
    assert_long_equal(loop.tick(loop.context).run, csContinue);
    // The queue borrows the Midi, never the reader's channel map.
    run_loop_free(1, &loop, 0);
    assert_double_equal(m.pads[64].velocity, 0);
    control_queue_drain();
    assert_double_equal(m.pads[64].velocity, 90.0 / 127);
    control_queue_stop();
}
