#include "../../src/func/op/sum.h"
#include "../../src/run/cli.h"
#include "../util/test.h"

static void test_cli_options(void)
{
    Cli options;
    char *play_args[] = {"bin/piece"};
    assert_long_equal(cli_parse(1, play_args, &options), csErrorNone);
    assert(options.play && !options.filename[0]);
    assert_double_equal(options.gain, 1);

    char *both[] = {"bin/piece", "--play", "--wav", "--perf"};
    assert_long_equal(cli_parse(4, both, &options), csErrorNone);
    assert(options.play && options.perf);
    assert_long_equal(strcmp(options.filename, "output/piece.wav"), 0);

    char *args[] = {"piece", "--write", "output/test.wav", "--duration", "1"};
    assert_long_equal(cli_parse(5, args, &options), csErrorNone);
    assert(!options.play);
    assert_long_equal(cli_parse(4, args, &options), csErrorInvalidArgument);
    args[4] = "nan";
    assert_long_equal(cli_parse(5, args, &options), csErrorInvalidArgument);
    args[4] = "1s";
    assert_long_equal(cli_parse(5, args, &options), csErrorInvalidArgument);
    args[4] = "0";
    assert_long_equal(cli_parse(5, args, &options), csErrorInvalidArgument);
    args[3] = "--wav";
    assert_long_equal(cli_parse(4, args, &options), csErrorInvalidArgument);
    args[1] = "--start";
    args[2] = "-1";
    assert_long_equal(cli_parse(3, args, &options), csErrorInvalidArgument);
}

void test_cli(void)
{
    logger_set_level(LoggerLevelMute);
    test_cli_options();

    char path[] = "output/cli-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0);
    assert_long_equal(close(fd), 0);

    // A loop needs a stop time. A timed composition ends at its own limit.
    char *args[] = {"test", "--write", path, "--start", "0.01", "--duration", "0.02", "--gain", "0.5"};
    assert_long_equal(cli(3, args, const_(1)), csErrorInvalidArgument);
    assert_long_equal(cli_time(5, args, .01, const_(1)), csErrorInvalidArgument);
    Func *ramp = sum_create(const_(1. / 1024));
    assert_long_equal(cli_time_stereo(9, args, .02, ramp, const_(-1)), csErrorNone);
    PcmBuffer out = {0};
    assert_long_equal(reader_read_filename(&out, path), csErrorNone);
    assert_long_equal(out.channel_count, 2);
    assert_long_equal(out.sample_count, 441);
    for (size_t i = 0; i < out.sample_count; i++)
    {
        assert_long_equal(out.samples[i * 2], (441 + i) * 8);
        assert_long_equal(out.samples[i * 2 + 1], -8192);
    }
    reader_free(&out);

    assert_long_equal(cli(7, args, const_(.5)), csErrorNone);
    assert_long_equal(reader_read_filename(&out, path), csErrorNone);
    assert_long_equal(out.sample_count, 882);
    assert_long_equal(out.channel_count, 1);
    assert_long_equal(out.samples[0], sampler_quantize(.5 * PLAYER_GAIN));

#ifdef ALLOC_TRACE
    // The caller still owns the loaded samples after both direct and scaled writes.
    Cli borrowed;
    assert_long_equal(cli_parse(3, args, &borrowed), csErrorNone);
    assert_long_equal(cli_pcm(&borrowed, out), csErrorNone);
    assert_not_null(alloc_list_find(out.samples));
    borrowed.gain = .5;
    assert_long_equal(cli_pcm(&borrowed, out), csErrorNone);
    assert_not_null(alloc_list_find(out.samples));
    assert_long_equal(func_list_size(), 0);
#endif
    reader_free(&out);

    // PCM start and duration use the actual source rate, with no second
    // application of the player's mix headroom or modification of the source.
    sample_t samples[] = {7, 8, INT16_MIN, INT16_MAX, -2000, 20, 10, -3};
    PcmBuffer song = {samples, 4, 2, 100};
    Cli options;
    assert_long_equal(cli_parse(7, args, &options), csErrorNone);
    assert_long_equal(cli_pcm(&options, song), csErrorNone);
    assert_long_equal(reader_read_filename(&out, path), csErrorNone);
    assert_long_equal(out.sample_rate, 100);
    assert_long_equal(out.sample_count, 2);
    assert_long_equal(memcmp(out.samples, samples + 2, 4 * sizeof(sample_t)), 0);
    reader_free(&out);
    options.gain = .5;
    assert_long_equal(cli_pcm(&options, song), csErrorNone);
    assert_long_equal(reader_read_filename(&out, path), csErrorNone);
    assert_long_equal(out.samples[0], -16384);
    assert_long_equal(out.samples[1], 16383);
    assert_long_equal(samples[2], INT16_MIN);
    reader_free(&out);
    assert_long_equal(remove(path), 0);
    logger_set_level(LOGGER_LEVEL_DEFAULT);
}
