#include "../../src/func/gen/const.h"
#include "../../src/func/gen/saw.h"
#include "../../src/io/reader.h"
#include "../../src/io/writer.h"
#include "../util/test.h"

void test_reader(void)
{
    Func *channels[] = {saw_create(const_create(0.1))};
    char buffer[1024] = {0};
    FILE *file1 = fmemopen_(buffer, sizeof(buffer), "w");
    assert_long_equal(writer_write_channels_no_cleanup(1.0, file1, 10, 1, channels), csErrorNone);
    func_free();
    assert_long_equal(fclose_(file1), 0);
    FILE *file2 = fmemopen_(buffer, sizeof(buffer), "r");
    PcmBuffer buffer2 = {0};
    assert_long_equal(reader_read_file(&buffer2, file2), csErrorNone);
    assert_long_equal(fclose_(file2), 0);
    assert_long_equal(buffer2.sample_count, 10);
    assert_long_equal(buffer2.channel_count, 1);
    assert_long_equal(buffer2.sample_rate, 10);
    assert_long_equal(reader_sample(&buffer2, 0.1, -1), 0);
    assert_long_equal(reader_sample(&buffer2, 0.1, 1), 0);
    assert_long_equal(reader_sample(&buffer2, -1, 0), 0);
    assert_long_equal(reader_sample(&buffer2, NAN, 0), 0);
    assert_long_equal(reader_sample(&buffer2, INFINITY, 0), 0);
    reader_free(&buffer2);

    // Distinguish an incomplete header from a valid header with a missing last sample.
    logger_set_level(LoggerLevelMute);
    PcmBuffer truncated = {0};
    FILE *short_header = fmemopen_(buffer, sizeof(WavHeader) - 1, "r");
    assert_not_null(short_header);
    assert_long_equal(reader_read_file(&truncated, short_header), csErrorWav);
    assert_null(truncated.samples);
    assert_long_equal(fclose_(short_header), 0);

    FILE *short_data = fmemopen_(buffer, sizeof(WavHeader) + 9 * sizeof(sample_t), "r");
    assert_not_null(short_data);
    assert_long_equal(reader_read_file(&truncated, short_data), csErrorFileRead);
    assert_null(truncated.samples);
    assert_long_equal(fclose_(short_data), 0);

    WavHeader huge = {0};
    assert_long_equal(wav_header_update(&huge, 1000000000, 2, 44100), csErrorNone);
    FILE *missing = fmemopen_(&huge, sizeof(huge), "r");
    assert_long_equal(reader_read_file(&truncated, missing), csErrorFileRead);
    assert_null(truncated.samples);
    assert_long_equal(fclose_(missing), 0);
}
