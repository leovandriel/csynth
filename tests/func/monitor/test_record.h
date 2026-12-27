#include "../../../src/func/gen/const.h"
#include "../../../src/func/monitor/record.h"
#include "../../../src/func/op/sum.h"
#include "../../../src/func/time/times.h"
#include "../../util/test.h"

void test_record(void)
{
    char buffer[1024] = {0};
    FILE *file = fmemopen_(buffer, sizeof(buffer), "wb");
    Gen *gen = gen_create(record_create(file, 10, 1, (Func *[]){sum_create(const_create(0.1))}));
    assert_double_equal(gen_eval(gen, NULL), 0.0);
    assert_double_equal(gen_eval(gen, NULL), 0.1);
    assert_double_equal(gen_eval(gen, NULL), 0.2);
    assert_double_equal(gen_eval(gen, NULL), 0.3);
    // The ramp restarts, but recording continues in the same file.
    gen_reset(gen);
    assert_double_equal(gen_eval(gen, NULL), 0.0);
    assert_double_equal(gen_eval(gen, NULL), 0.1);
    gen_free(gen);
    WavHeader header = *(WavHeader *)buffer;
    size_t sample_count = 0;
    size_t channel_count = 0;
    size_t sample_rate = 0;
    assert_long_equal(wav_header_parse(&header, &sample_count, &channel_count, &sample_rate), csErrorNone);
    assert_long_equal(sample_count, 6);
    assert_long_equal(channel_count, 1);
    assert_long_equal(sample_rate, 10);
    sample_t *data = (sample_t *)(buffer + sizeof(header));
    assert_long_equal(data[0], 0);
    assert_long_equal(data[1], 3276);
    assert_long_equal(data[2], 6553);
    assert_long_equal(data[3], 9830);
    assert_long_equal(data[4], 0);
    assert_long_equal(data[5], 3276);
    func_free();

    // Four stereo frames take 16 bytes of 16-bit PCM.
    char stereo[1024] = {0};
    file = fmemopen_(stereo, sizeof(stereo), "wb");
    assert_not_null(file);
    gen = gen_create(record_create(file, 44100, 2, (Func *[]){const_create(.5), const_create(-.25)}));
    for (int i = 0; i < 4; i++)
    {
        assert_double_equal(gen_eval(gen, NULL), .25);
    }
    gen_free(gen);
    func_free();
    memcpy(&header, stereo, sizeof(header));
    assert_long_equal(header.data_size, 16);
    assert_long_equal(wav_header_parse(&header, &sample_count, &channel_count, &sample_rate), csErrorNone);
    assert_long_equal(sample_count, 4);
    assert_long_equal(channel_count, 2);
    assert_long_equal(sample_rate, 44100);
    sample_t expected[] = {16384, -8192, 16384, -8192, 16384, -8192, 16384, -8192};
    assert_long_equal(memcmp(stereo + sizeof(header), expected, sizeof(expected)), 0);

    // Recording follows the output clock even inside pitch and tempo changes.
    char automatic[1024] = {0};
    file = fmemopen_(automatic, sizeof(automatic), "wb");
    assert_not_null(file);
    Func *recorder = record_create(file, 0, ARGS_FUNC(const_(.5), const_(-.25)));
    Sampler *sampler = sampler_create(48000, ARGS_FUNC(tempo_(.5, pitch_(3, recorder))));
    assert_not_null(sampler);
    sampler->gain = .5; // Monitor gain must not affect the recorded signal.
    sample_t samples[4];
    sampler_sample(sampler, 2, samples);
    gen_reset(sampler->channels[0]->gen);
    sampler_sample(sampler, 2, samples + 2);
    sampler_free(sampler);
    func_free();
    memcpy(&header, automatic, sizeof(header));
    assert_long_equal(wav_header_parse(&header, &sample_count, &channel_count, &sample_rate), csErrorNone);
    assert_long_equal(sample_rate, 48000);
    assert_long_equal(sample_count, 4);
    assert_long_equal(channel_count, 2);
    assert_long_equal(memcmp(automatic + sizeof(header), expected, sizeof(expected)), 0);
}
