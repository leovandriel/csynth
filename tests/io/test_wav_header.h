#include "../../src/io/wav_header.h"
#include "../util/test.h"

void test_wav_header(void)
{
    WavHeader header = {0};
    wav_header_update(&header, 2, 1, 4);
    size_t sample_count = 0;
    size_t channel_count = 0;
    size_t sample_rate = 0;
    assert_long_equal(wav_header_parse(&header, &sample_count, &channel_count, &sample_rate), csErrorNone);
    assert_long_equal(sample_count, 2);
    assert_long_equal(channel_count, 1);
    assert_long_equal(sample_rate, 4);

    logger_set_level(LoggerLevelMute);
    // A failed read must close the file it opened.
    const char *path = "bin/test-header.wav";
    assert_long_equal(wav_header_write_filename(&header, path), csErrorNone);
    WavHeader copy = {0};
    assert_long_equal(wav_header_read_filename(&copy, path), csErrorNone);
    assert_long_equal(memcmp(&copy, &header, sizeof(header)), 0);
    FILE *short_file = fopen_(path, "wb");
    assert_not_null(short_file);
    assert_long_equal(fclose_(short_file), 0);
    assert_long_equal(wav_header_read_filename(&copy, path), csErrorWav);
    assert_long_equal(remove(path), 0);
    assert_long_equal(wav_header_read_filename(&copy, path), csErrorFileOpen);

    WavHeader invalid[] = {header, header, header, header, header, header, header, header, header, header, header};
    invalid[0].riff_type[0] = 'X';
    invalid[1].format_type = 3; // IEEE float
    invalid[2].format_size++;
    invalid[3].file_size--;
    invalid[4].byte_rate++;
    invalid[5].block_align++;
    invalid[6].bits_sample = 8;
    invalid[7].num_channels = invalid[7].block_align = invalid[7].byte_rate = 0;
    invalid[8].sample_rate = invalid[8].byte_rate = 0;
    invalid[9].data_size++;
    invalid[9].file_size++;
    invalid[10].data_size = UINT32_MAX - 1;
    invalid[10].file_size = (uint32_t)(invalid[10].data_size + WAV_HEADER_SIZE);
    assert_long_equal(wav_header_update(&header, SIZE_MAX, 2, 44100), csErrorWav);
    assert_long_equal(wav_header_update(&header, 1, UINT16_MAX, 44100), csErrorWav);
    assert_long_equal(wav_header_update(&header, 1, 2, UINT32_MAX), csErrorWav);
    for (size_t i = 0; i < ARRAY_SIZE(invalid); i++)
    {
        assert_long_equal(wav_header_parse(&invalid[i], &sample_count, &channel_count, &sample_rate), csErrorWav);
    }
}
