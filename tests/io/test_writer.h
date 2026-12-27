#include <sys/stat.h>
#include <unistd.h>

#include "../../src/func/gen/const.h"
#include "../../src/func/gen/rand.h"
#include "../../src/func/gen/saw.h"
#include "../../src/func/gen/wav.h"
#include "../../src/func/op/sum.h"
#include "../../src/io/writer.h"
#include "../util/test.h"

static void test_writer_stereo(void)
{
    // One full writer buffer and a short tail. The ramp exposes skipped or repeated frames.
    enum
    {
        frames = WRITER_BUFFER_SIZE / 2 + 3
    };
    char bytes[sizeof(WavHeader) + frames * 2 * sizeof(sample_t) + 1] = {0};
    Func *channels[] = {sum_create(const_create(1.0 / 4096)), const_create(-.5)};
    FILE *file = fmemopen_(bytes, sizeof(bytes), "w");
    assert_not_null(file);
    assert_long_equal(writer_write_channels_no_cleanup(1, file, frames, ARRAY_ARGS(channels)), csErrorNone);
    assert_long_equal(ftell(file), sizeof(bytes) - 1);
    assert_long_equal(fclose_(file), 0);
    func_free();

    file = fmemopen_(bytes, sizeof(bytes) - 1, "r");
    assert_not_null(file);
    PcmBuffer pcm = {0};
    assert_long_equal(reader_read_file(&pcm, file), csErrorNone);
    assert_long_equal(fclose_(file), 0);
    assert_long_equal(pcm.channel_count, 2);
    assert_long_equal(pcm.sample_rate, frames);
    assert_long_equal(pcm.sample_count, frames);
    for (int i = 0; i < frames; i++)
    {
        double time = (double)i / frames;
        assert_long_equal(reader_sample(&pcm, time, 0), i * 8);
        assert_long_equal(reader_sample(&pcm, time, 1), -16384);
    }
    assert_long_equal(reader_sample(&pcm, 1, 1), 0);
    reader_free(&pcm);
}

static void test_writer_round_trip(void)
{
    sample_t samples[] = {INT16_MIN, -1, 0, 1, INT16_MAX};
    PcmBuffer pcm = {.samples = samples, .sample_count = ARRAY_SIZE(samples), .channel_count = 1, .sample_rate = 48000};
    char bytes[sizeof(WavHeader) + sizeof(samples) + 1] = {0};
    FILE *file = fmemopen_(bytes, sizeof(bytes), "w");
    assert_not_null(file);
    Func *signal = wav_create(pcm, false, 0, const_(1.0 / 48000));
    assert_long_equal(writer_write_channels_no_cleanup(5.0 / 48000, file, 48000, ARGS_FUNC(signal)), csErrorNone);
    assert_long_equal(fclose_(file), 0);
    assert_long_equal(memcmp(bytes + sizeof(WavHeader), samples, sizeof(samples)), 0);
    func_free();
}

static void test_writer_wide(void)
{
    enum
    {
        count = WRITER_BUFFER_SIZE + 1
    };
    Func *channels[count];
    Func *silence = const_(0);
    for (size_t i = 0; i < count; i++)
    {
        channels[i] = silence;
    }
    channels[count - 1] = const_(.5);
    char bytes[sizeof(WavHeader) + 2 * count * sizeof(sample_t) + 1] = {0};
    FILE *file = fmemopen_(bytes, sizeof(bytes), "w");
    assert_not_null(file);
    assert_long_equal(writer_write_channels_no_cleanup(1, file, 2, ARRAY_ARGS(channels)), csErrorNone);
    assert_long_equal(fclose_(file), 0);
    sample_t samples[2 * count];
    memcpy(samples, bytes + sizeof(WavHeader), sizeof(samples));
    assert_long_equal(samples[count - 1], 16384);
    assert_long_equal(samples[count], 0);
    assert_long_equal(samples[2 * count - 1], 16384);
    func_free();
}

static void test_writer_replace(void)
{
    char filename[] = "output/render-XXXXXX";
    int fd = mkstemp(filename);
    assert(fd >= 0);
    struct stat original;
    assert_long_equal(fstat(fd, &original), 0);
    assert_long_equal(close(fd), 0);

    // A regular file cannot be a parent directory. Retry with the same graph.
    char bad_path[sizeof(filename) + sizeof("/take.wav")];
    snprintf(bad_path, sizeof(bad_path), "%s/take.wav", filename);
    Func *note = _(.5);
    assert_long_equal(write_mono(1, bad_path, note), csErrorFileOpen);
    assert_long_equal(func_list_size(), 1);
    assert_long_equal(writer_write_channels_filename(1, filename, 2, ARGS_FUNC(note)), csErrorNone);
    struct stat info;
    assert_long_equal(stat(filename, &info), 0);
    assert_long_equal(info.st_ino, original.st_ino);
    assert_long_equal(info.st_mode, original.st_mode);
    assert_long_equal(write_mono(1, filename, NULL), csErrorInit);
    PcmBuffer invalid = {.sample_count = 1};
    assert_long_equal(writer_write_filename(&invalid, filename), csErrorInvalidArgument);

    PcmBuffer saved = {0};
    assert_long_equal(reader_read_filename(&saved, filename), csErrorNone);
    assert_long_equal(saved.sample_count, 2);
    assert_long_equal(saved.samples[0], 16384);
    saved.samples[0] = -1;
    assert_long_equal(writer_write_filename(&saved, filename), csErrorNone);
    reader_free(&saved);
    assert_long_equal(reader_read_filename(&saved, filename), csErrorNone);
    assert_long_equal(saved.samples[0], -1);
    reader_free(&saved);
    assert_long_equal(remove(filename), 0);
}

void test_writer(void)
{
    Func *channels[] = {saw_create(const_create(0.1))};
    char buffer[1024] = {0};
    FILE *file = fmemopen_(buffer, sizeof(buffer), "w");
    assert_long_equal(writer_write_channels_no_cleanup(1.0, file, 10, 1, channels), csErrorNone);
    assert_long_equal(ftell(file), sizeof(WavHeader) + 10 * sizeof(sample_t));
    func_free();
    assert_long_equal(fclose_(file), 0);
    WavHeader header = *(WavHeader *)buffer;
    size_t sample_count = 0;
    size_t channel_count = 0;
    size_t sample_rate = 0;
    assert_long_equal(wav_header_parse(&header, &sample_count, &channel_count, &sample_rate), csErrorNone);
    assert_long_equal(sample_count, 10);
    assert_long_equal(channel_count, 1);
    assert_long_equal(sample_rate, 10);
    sample_t *data = (sample_t *)(buffer + sizeof(header));
    assert_long_equal(data[0], 0);
    assert_long_equal(data[1], 6553);
    assert_long_equal(data[2], 13107);
    assert_long_equal(data[3], 19660);
    assert_long_equal(data[4], 26214);
    assert_long_equal(data[5], 32767);
    assert_long_equal(data[6], -26214);
    assert_long_equal(data[7], -19660);
    assert_long_equal(data[8], -13107);
    assert_long_equal(data[9], -6553);
    test_writer_stereo();
    test_writer_round_trip();
    test_writer_wide();

    logger_set_level(LoggerLevelMute);
    FILE *invalid = fmemopen_(buffer, sizeof(buffer), "w");
    assert_long_equal(writer_write_channels_no_cleanup(1, invalid, 44100, 0, NULL), csErrorWav);
    assert_long_equal(writer_write_channels_no_cleanup(1, invalid, 44100, 1, NULL), csErrorInvalidArgument);
    assert_long_equal(writer_write_channels_no_cleanup(NAN, invalid, 44100, 1, NULL), csErrorInvalidArgument);
    assert_long_equal(writer_write_channels_no_cleanup(-1, invalid, 44100, 1, NULL), csErrorInvalidArgument);

    // Keep the cause and the path to the failed output channel.
    char messages[1024] = {0};
    FILE *log = fmemopen_(messages, sizeof(messages), "w");
    assert_not_null(log);
    logger_set_file(log);
    logger_set_level(LoggerLevelError);
    assert_long_equal(writer_write_channels_no_cleanup(1, invalid, 44100, ARGS_FUNC(_(1), rand_roll_create(0, 0))), csErrorInit);
    logger_set_level(LoggerLevelMute);
    logger_set_file(NULL);
    assert_long_equal(fclose_(log), 0);
    const char *cause = strstr(messages, "roll needs at least one side");
    assert_not_null(cause);
    const char *missing = strstr(cause, "Missing function");
    assert_not_null(missing);
    const char *channel = strstr(missing, "channel 2");
    assert_not_null(channel);
    assert_not_null(strstr(channel, "sampler for WAV output"));
    assert_long_equal(ftell(invalid), 0);
    assert_long_equal(fclose_(invalid), 0);
    func_free();
    test_writer_replace();

#ifdef FILE_TRACE
    // A caller-owned stream stays tracked across cleanup until we close it.
    FILE *stream = fmemopen_(buffer, sizeof(buffer), "w");
    assert_not_null(stream);
    assert_long_equal(writer_write_channels_file(0, stream, 44100, ARGS_FUNC(const_(0))), csErrorNone);
    assert_not_null(file_list_find(stream));
    assert_long_equal(fclose_(stream), 0);

    // Only a valid render opens a file. Close it before cleanup.
    size_t closed = file_stat().close_count;
    assert_long_equal(write_mono(0, "/dev/null", const_(0)), csErrorNone);
    assert_long_equal(file_stat().close_count, closed + 1);
    assert_long_equal(write_mono(-1, "/dev/null", const_(0)), csErrorInvalidArgument);
    assert_long_equal(file_stat().close_count, closed + 1);
#endif
}
