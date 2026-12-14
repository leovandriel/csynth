#include "./test_play.h"

#include "../../src/run/play_keyboard.h"

void test_play_keyboard(void)
{
    void (*previous)(int) = signal(SIGINT, SIG_IGN);
    assert_long_equal(play_keyboard(const_(1)), csErrorNone);
    assert_long_equal(test_play_count, 1);
    assert_long_equal(play_keyboard_stereo(const_(1), const_(2)), csErrorNone);
    assert_long_equal(test_play_count, 2);
    void (*restored)(int) = signal(SIGINT, previous);
    assert(restored == SIG_IGN);
}
