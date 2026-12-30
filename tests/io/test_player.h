#include "../../src/event/keyboard_input.h"
#include "../../src/func/control/keys.h"
#include "../../src/func/gen/const.h"
#include "../../src/io/player.h"
#include "../util/test.h"

void test_player(void)
{
    Keys keys = {0};
    Func *inputs[] = {tap(&keys, 'k', const_(.5)), const_(-.25)};
    Sampler *sampler = sampler_create(48000, 2, inputs);
    sampler->gain = .5;
    sample_t samples[4] = {0};
    control_queue_start();
    assert_long_equal(player_callback(NULL, samples, 1, NULL, 0, sampler), paContinue);
    assert_long_equal(samples[0], 0);
    assert_long_equal(samples[1], sampler_quantize(-.125));

    assert(monitor_start());
    keyboard_input_send(&keys, 0, 'k');
    assert_long_equal(player_callback(NULL, samples, 2, NULL, 0, sampler), paContinue);
    assert_long_equal(samples[0], sampler_quantize(.25));
    assert_long_equal(samples[2], sampler_quantize(.25));
    assert_long_equal(samples[3], sampler_quantize(-.125));
    MonitorFrame captured[2];
    assert_long_equal(monitor_read(captured, 2), 2);
    for (int i = 0; i < 2; i++)
    {
        assert_long_equal(captured[i].left, samples[2 * i]);
        assert_long_equal(captured[i].right, samples[2 * i + 1]);
    }
    monitor_stop();
    control_queue_stop();
    sampler_free(sampler);
    func_free();
    assert_long_equal(control_event_count(), 0);
}
