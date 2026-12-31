#ifndef CSYNTH_WAV_PLAY_H
#define CSYNTH_WAV_PLAY_H

#ifdef WAV_PLAYBACK
#include <portaudio.h>

#include "../../../src/io/reader.h"

typedef struct
{
    PcmBuffer buffer;
    size_t offset;
} PlayData;

static int play_callback(CS_UNUSED const void *input, void *output_, size_t count, CS_UNUSED const PaStreamCallbackTimeInfo *info, CS_UNUSED PaStreamCallbackFlags flags, void *data_)
{
    PlayData *data = (PlayData *)data_;
    int16_t *output = (int16_t *)output_;
    for (size_t frame = 0; frame < count; frame++)
    {
        for (size_t index = 0; index < data->buffer.channel_count; index++)
        {
            *(output++) = data->buffer.samples[data->offset];
            data->offset++;
            if (data->offset >= data->buffer.sample_count * data->buffer.channel_count)
            {
                data->offset = 0;
            }
        }
    }
    return paContinue;
}

static csError playback_error(const char *action, PaError error)
{
    return error_type_message(csErrorPortAudio, "Unable to %s: %s", action, Pa_GetErrorText(error));
}

static csError play_stream(PlayData *data)
{
    PaStream *stream = NULL;
    PaError error = Pa_OpenDefaultStream(&stream, 0, (int)data->buffer.channel_count, paInt16,
                                         (double)data->buffer.sample_rate, 256, play_callback, data);
    if (error != paNoError)
    {
        return playback_error("open stream", error);
    }
    error = Pa_StartStream(stream);
    if (error != paNoError)
    {
        Pa_CloseStream(stream);
        return playback_error("start stream", error);
    }
    getchar();
    error = Pa_StopStream(stream);
    PaError close_error = Pa_CloseStream(stream);
    if (error != paNoError)
    {
        return playback_error("stop stream", error);
    }
    return close_error == paNoError ? csErrorNone : playback_error("close stream", close_error);
}

// Loop the recording until Enter is pressed.
static csError play(PcmBuffer buffer)
{
    PaError status = Pa_Initialize();
    if (status != paNoError)
    {
        return playback_error("initialize", status);
    }
    PlayData data = {.buffer = buffer};
    csError error = play_stream(&data);
    status = Pa_Terminate();
    if (!error && status != paNoError)
    {
        return playback_error("terminate", status);
    }
    return error;
}
#endif // WAV_PLAYBACK

#endif // CSYNTH_WAV_PLAY_H
