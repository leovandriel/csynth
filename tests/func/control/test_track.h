#include <unistd.h>

#include "../../../src/event/keyboard_input.h"
#include "../../../src/func/control/controls.h"
#include "../../util/test.h"

void test_track(void)
{
    char filename[] = "output/track-XXXXXX";
    int fd = mkstemp(filename);
    assert(fd >= 0);
    assert_long_equal(close(fd), 0);

    Gen *gen = gen_create(track_create(filename, const_(.75)));
    Keys live = {0};
    keyboard_input_send(&live, .25, 'x');
    gen_reset(gen);
    control_event_broadcast_midi(.5, MidiTypeNoteOn, 0, 60, 80);
    keyboard_input_send(&live, .75, 'z');
    assert_double_equal(gen_eval(gen, NULL), .75);
    gen_free(gen);
    assert_long_equal(control_event_count(), 0);

    KeyList keys = {0};
    assert_long_equal(key_list_read_filename(&keys, filename), csErrorNone);
    Keys playback = {0};
    Func *notes = add(tap(&playback, 'x', _(1)), tap(&playback, 'z', _(2)));
    Gen *song = gen_create(replay(&playback, filename, notes));
    assert_long_equal(unlink(filename), 0);
    Eval eval = {.params = {[EvalParamTempoTick] = .25}};
    assert_double_equal(gen_eval(song, &eval), 0);
    assert_double_equal(gen_eval(song, &eval), 1);
    assert_double_equal(gen_eval(song, &eval), 1);
    assert_double_equal(gen_eval(song, &eval), 3);
    assert_double_equal(live.presses['x'], 1);
    assert_double_equal(live.presses['z'], 1);
    gen_free(song);
    assert_not_null(keys.head);
    assert_not_null(keys.head->next);
    assert_ptr_equal(keys.head->next, keys.tail);
    assert_long_equal(keys.head->key, 'x');
    assert_double_equal(keys.head->time, .25);
    assert_long_equal(keys.tail->key, 'z');
    assert_double_equal(keys.tail->time, .75);
    key_list_clear(&keys);
    func_free();
}
