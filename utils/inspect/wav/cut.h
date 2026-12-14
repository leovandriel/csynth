#ifndef CSYNTH_WAV_CUT_H
#define CSYNTH_WAV_CUT_H

#include "../../../src/io/writer.h"

/**
 * @brief Cut a WAV file.
 *
 * @param start Start sample index.
 * @param length Maximum number of frames to copy.
 * @param in_filename Input filename.
 * @param out_filename Output filename.
 * @return csError Error code, zero on success.
 */
static csError cut(size_t start, size_t length, const char *in_filename, const char *out_filename)
{
    PcmBuffer buffer = {0};
    csError error = reader_read_filename(&buffer, in_filename);
    if (error)
    {
        return error;
    }
    if (start > buffer.sample_count)
    {
        reader_free(&buffer);
        return error_type_message(csErrorInvalidArgument, "Start is past the end of the recording");
    }
    PcmBuffer slice = buffer;
    slice.sample_count -= start;
    if (length < slice.sample_count)
    {
        slice.sample_count = length;
    }
    if (start)
    {
        slice.samples += start * buffer.channel_count;
    }
    error = writer_write_filename(&slice, out_filename);
    reader_free(&buffer);
    return error;
}

#endif // CSYNTH_WAV_CUT_H
