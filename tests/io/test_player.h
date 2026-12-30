#include "../../src/event/keyboard_input.h"
#include "../../src/func/control/keys.h"
#include "../../src/func/gen/const.h"
#include "../util/test.h"
#include <portaudio.h>

// A missing output device must release PortAudio before a retry.
static int terminations;
#define Pa_Initialize() paNoError
#define Pa_GetDefaultOutputDevice() paNoDevice
#define Pa_Terminate() (++terminations, paNoError)
#include "../../src/io/player.h"
#undef Pa_Initialize
#undef Pa_GetDefaultOutputDevice
#undef Pa_Terminate

void test_player(void)
{
    Keys keys = {0};
    Func *inputs[] = {tap(&keys, 'k', const_(.5)), const_(-.25)};
    logger_set_level(LoggerLevelMute);
    Player player = {0};
    assert_long_equal(player_open(&player, 48000, 2, inputs), csErrorInit);
    assert_long_equal(terminations, 1);
    assert_null(player.sampler);
    assert_null(player.stream);

    Sampler *sampler = sampler_create(48000, 2, inputs);
    sampler->gain = .5;
    sample_t samples[4] = {0};
    control_queue_start();
    assert_long_equal(player_open(&player, 48000, 2, inputs), csErrorInit);
    assert_long_equal(terminations, 1);
    assert_long_equal(player_callback(NULL, samples, 1, NULL, 0, sampler), paContinue);
    assert_long_equal(samples[0], 0);
    assert_long_equal(samples[1], sampler_quantize(-.125));

    keyboard_input_send(&keys, 'k');
    assert_long_equal(player_callback(NULL, samples, 2, NULL, 0, sampler), paContinue);
    assert_long_equal(samples[0], sampler_quantize(.25));
    assert_long_equal(samples[2], sampler_quantize(.25));
    assert_long_equal(samples[3], sampler_quantize(-.125));
    control_queue_stop();
    sampler_free(sampler);
    func_free();
}
