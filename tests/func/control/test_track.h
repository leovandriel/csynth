#include <unistd.h>

#include "../../../src/func/control/track.h"
#include "../../../src/func/gen/const.h"
#include "../../util/test.h"

void test_track(void)
{
    char filename[] = "output/track-XXXXXX";
    int fd = mkstemp(filename);
    assert(fd >= 0);
    assert_long_equal(close(fd), 0);

    Gen *gen = gen_create(track_create(filename, const_(.75)));
    control_event_broadcast_keyboard(.25, 'x');
    gen_reset(gen);
    control_event_broadcast_midi(.5, MidiTypeNoteOn, 0, 60, 80);
    control_event_broadcast_keyboard(.75, 'z');
    assert_double_equal(gen_eval(gen, NULL), .75);
    gen_free(gen);
    assert_long_equal(event_list_size(), 0);

    KeyList keys = {0};
    assert_long_equal(key_list_read_filename(&keys, filename), csErrorNone);
    assert_long_equal(unlink(filename), 0);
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
