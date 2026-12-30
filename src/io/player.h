#ifndef CSYNTH_PLAYER_H
#define CSYNTH_PLAYER_H

#include <portaudio.h>
#include <stdio.h>

#include "../event/control_queue.h"
#include "../util/logger.h"
#include "./monitor.h"
#include "./sampler.h"
#include "./trace_buffer.h"

typedef struct
{
    Sampler *sampler;
    PaStream *stream;
} Player;

static int player_callback(__U const void *input, void *output_, size_t count, __U const PaStreamCallbackTimeInfo *info, __U PaStreamCallbackFlags flags, void *data)
{
    control_queue_drain();
    Sampler *sampler = data;
    MonitorBlock block = monitor_begin(count);
    trace_buffer_begin(block, &sampler->eval);
    sampler_sample(sampler, count, output_);
    trace_buffer_end();
    monitor_commit(block, output_, sampler->count, sampler->eval.wall_tick);
    return paContinue;
}

csError player_play_pause(PaStream *stream)
{
    PaError paused = Pa_IsStreamStopped(stream);
    if (paused == 1)
    {
        PaError pa_error = Pa_StartStream(stream);
        if (pa_error != paNoError)
        {
            return error_type_message(csErrorPortAudio, "Unable to start stream: %s", Pa_GetErrorText(pa_error), pa_error);
        }
    }
    else if (paused == 0)
    {
        PaError pa_error = Pa_StopStream(stream);
        if (pa_error != paNoError)
        {
            return error_type_message(csErrorPortAudio, "Unable to stop stream: %s", Pa_GetErrorText(pa_error), pa_error);
        }
    }
    else
    {
        return paused;
    }
    return csErrorNone;
}

static csError player_open_callback(Player *player, size_t sample_rate, double gain, size_t start, size_t count, Func **channels, PaStreamCallback *callback, void *data)
{
    if (control_queue_active)
    {
        return error_type_message(csErrorInit, "A player is already using the control handlers");
    }
    PaError pa_error = Pa_Initialize();
    if (pa_error != paNoError)
    {
        return error_type_message(csErrorPortAudio, "Unable to initialize: %s", Pa_GetErrorText(pa_error), pa_error);
    }
    PaDeviceIndex device = Pa_GetDefaultOutputDevice();
    if (device == paNoDevice)
    {
        Pa_Terminate();
        return error_type_message(csErrorInit, "No default audio device");
    }
    const PaDeviceInfo *device_info = Pa_GetDeviceInfo(device);
    if (device_info == NULL)
    {
        Pa_Terminate();
        return error_type_message(csErrorPortAudio, "Unable to get device info");
    }
    log_info("Audio device: %s", device_info->name);
    PaStreamParameters params = {
        .device = device,
        .channelCount = (int)count,
        .sampleFormat = paInt16,
        .suggestedLatency = device_info->defaultLowOutputLatency,
        .hostApiSpecificStreamInfo = NULL,
    };
    player->sampler = trace_buffer_sampler(sample_rate, count, channels);
    if (player->sampler == NULL)
    {
        Pa_Terminate();
        return error_type_message(csErrorInit, "Unable to create sampler for playback");
    }
    player->sampler->gain = gain;
    sampler_skip(player->sampler, start);
    log_info("Sampler created: %zu funcs, %zu gens, %zu handlers", func_list_size(), sampler_gen_count(player->sampler), control_event_count());
    player->stream = NULL;
    pa_error = Pa_OpenStream(&player->stream, NULL, &params, (int)sample_rate, paFramesPerBufferUnspecified, paNoFlag, callback ? callback : player_callback, callback ? data : player->sampler);
    if (pa_error != paNoError)
    {
        sampler_free(player->sampler);
        Pa_Terminate();
        return error_type_message(csErrorPortAudio, "Unable to open stream: %s", Pa_GetErrorText(pa_error), pa_error);
    }
    const PaStreamInfo *stream_info = Pa_GetStreamInfo(player->stream);
    if (stream_info == NULL)
    {
        sampler_free(player->sampler);
        Pa_CloseStream(player->stream);
        Pa_Terminate();
        return error_type_message(csErrorPortAudio, "Unable to get stream info");
    }
    log_info("Stream opened: %.1f ms, %.3f kHz", stream_info->outputLatency * 1e3, stream_info->sampleRate * 1e-3);
    control_queue_start();
    pa_error = Pa_StartStream(player->stream);
    if (pa_error != paNoError)
    {
        Pa_CloseStream(player->stream);
        control_queue_stop();
        sampler_free(player->sampler);
        Pa_Terminate();
        return error_type_message(csErrorPortAudio, "Unable to start stream: %s", Pa_GetErrorText(pa_error), pa_error);
    }
    return csErrorNone;
}

/** @brief Play channels with PortAudio output. */
csError player_open_gain(Player *player, size_t sample_rate, double gain, size_t count, Func **channels)
{
    return player_open_callback(player, sample_rate, gain, 0, count, channels, NULL, NULL);
}

/** Leave headroom for mixing during live playback. */
#define PLAYER_GAIN .5

csError player_open(Player *player, size_t sample_rate, size_t count, Func **channels)
{
    return player_open_gain(player, sample_rate, PLAYER_GAIN, count, channels);
}

csError player_close(Player *player)
{
    PaError pa_error = Pa_CloseStream(player->stream);
    PaError terminate_error = Pa_Terminate();
    control_queue_stop();
    sampler_free(player->sampler);
    if (pa_error != paNoError)
    {
        return error_type_message(csErrorPortAudio, "Unable to close stream: %s", Pa_GetErrorText(pa_error), pa_error);
    }
    if (terminate_error != paNoError)
    {
        return error_type_message(csErrorPortAudio, "Unable to terminate: %s", Pa_GetErrorText(terminate_error), terminate_error);
    }
    return csErrorNone;
}

#endif // CSYNTH_PLAYER_H
