#include <signal.h>

#include "../../src/func/gen/const.h"
#include "../../src/run/run.h"
#include "../util/test.h"

// Simulate an interrupt on the first tick without starting PortAudio.
#define CSYNTH_PLAYER_RUN_H

static int test_play_ticks;

static csRunOrError test_play_stop(CS_UNUSED void *context)
{
    if (++test_play_ticks > 1)
    {
        return (csRunOrError){.error = csErrorSome};
    }
    raise(SIGINT);
    return (csRunOrError){.run = csContinue};
}

static size_t test_play_count;

static RunLoop player_run_channels(size_t count, Func **channels)
{
    test_play_ticks = 0;
    test_play_count = count;
    for (size_t i = 0; i < count; i++)
    {
        assert_not_null(channels[i]);
    }
    return (RunLoop){.tick = test_play_stop};
}

#define player_run(...) player_run_channels(ARGS_FUNC(__VA_ARGS__))
#include "../../src/run/play.h"

void test_play(void)
{
    void (*previous)(int) = signal(SIGINT, SIG_IGN);
    assert_long_equal(play(const_(1)), csErrorNone);
    assert_long_equal(test_play_count, 1);
    assert_long_equal(play_stereo(const_(1), const_(2)), csErrorNone);
    assert_long_equal(test_play_count, 2);
    assert_long_equal(play_multi(const_(1), const_(2), const_(3)), csErrorNone);
    assert_long_equal(test_play_count, 3);
    assert_long_equal(play(const_(1), time_run(1)), csErrorNone);
    assert_long_equal(play_time(1, const_(1)), csErrorNone);
    void (*restored)(int) = signal(SIGINT, previous);
    assert(restored == SIG_IGN);
}
