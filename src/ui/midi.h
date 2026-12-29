#ifndef CSYNTH_MIDI_H
#define CSYNTH_MIDI_H

#include <portmidi.h>

#include "../event/midi_input.h"
#include "../util/logger.h"

#define MIDI_EVENT_BUFFER_SIZE 1024

/** @see midi_create */
typedef struct
{
    /** @brief PortMidi message stream. */
    PortMidiStream *stream;
    MidiChannels channels;
} MidiContext;

csError midi_init(MidiContext *context)
{
    PmError pm_error = Pm_Initialize();
    if (pm_error != pmNoError)
    {
        return error_type_message(csErrorPortMidi, "Unable to initialize: %s", Pm_GetErrorText(pm_error));
    }
    int count = Pm_CountDevices();
    if (count == 0)
    {
        Pm_Terminate();
        return error_type_message(csErrorMidi, "No MIDI devices found");
    }
    PmDeviceID input = Pm_GetDefaultInputDeviceID();
    if (input < 0)
    {
        Pm_Terminate();
        return error_type_message(csErrorMidi, "No default MIDI device found");
    }
    const PmDeviceInfo *info = Pm_GetDeviceInfo(input);
    if (info == NULL)
    {
        Pm_Terminate();
        return error_type_message(csErrorMidi, "Unable to get MIDI device info");
    }
    pm_error = Pm_OpenInput(&context->stream, input, NULL, MIDI_EVENT_BUFFER_SIZE, NULL, NULL);
    if (pm_error != pmNoError)
    {
        Pm_Terminate();
        return error_type_message(csErrorPortMidi, "Unable to terminate: %s", Pm_GetErrorText(pm_error));
    }
    log_info("MIDI initialized: %s, %s", info->name, info->interf);
    return csErrorNone;
}

csError midi_read_broadcast(MidiContext *context)
{
    PmEvent buffer[MIDI_EVENT_BUFFER_SIZE];
    int count = Pm_Read(context->stream, buffer, MIDI_EVENT_BUFFER_SIZE);
    if (count < 0)
    {
        PmError pm_error = count;
        if (pm_error == pmBufferOverflow)
        {
            for (size_t i = 1; i <= MIDI_CHANNEL_COUNT; i++)
            {
                if (context->channels.channel[i])
                {
                    midi_input_release(context->channels.channel[i]);
                }
            }
            log_error("MIDI buffer overflow, events were lost");
            return csErrorNone;
        }
        return error_type_message(csErrorPortMidi, "Unable to read: %s", Pm_GetErrorText(pm_error));
    }
    for (int i = 0; i < count; i++)
    {
        double time = (double)buffer[i].timestamp * 1e-3;
        uint8_t status = Pm_MessageStatus(buffer[i].message);
        MidiType type = status >> 4;
        uint8_t channel = status & 0x0F;
        uint8_t data1 = Pm_MessageData1(buffer[i].message);
        uint8_t data2 = Pm_MessageData2(buffer[i].message);
        midi_input_send(&context->channels, time, type, channel, data1, data2);
    }
    return csErrorNone;
}

void midi_free(MidiContext *context)
{
    PmError pm_error = Pm_Close(context->stream);
    if (pm_error != pmNoError)
    {
        return error_catch_message(csErrorPortMidi, "Unable to close: %s", Pm_GetErrorText(pm_error));
    }
    pm_error = Pm_Terminate();
    if (pm_error != pmNoError)
    {
        return error_catch_message(csErrorPortMidi, "Unable to terminate: %s", Pm_GetErrorText(pm_error));
    }
}

#endif // CSYNTH_MIDI_H
