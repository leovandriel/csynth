#ifndef CSYNTH_CONTROL_QUEUE_H
#define CSYNTH_CONTROL_QUEUE_H

#include <stdatomic.h>
#include <string.h>

#include "../ui/midi_state.h"
#include "./control_event.h"

// One producer (the run loop) and one consumer (the audio callback).
// Leave one slot for releasing held notes if a note-off would be lost.
#define CONTROL_QUEUE_CAPACITY 2048

typedef struct
{
    ControlEvent events[CONTROL_QUEUE_CAPACITY];
    atomic_size_t write;
    atomic_size_t read;
} ControlQueue;

static ControlQueue control_queue_global;
static bool control_queue_active; // Only accessed by the run loop.

static void control_input_dispatch(ControlEvent event)
{
    if (event.key.type == ControlEventTypeMidi)
    {
        MidiKey key = event.key.midi;
        midi_state_set(key.type, key.channel, key.data1, key.data2);
    }
    else if (event.key.type == ControlEventTypeAllNotesOff)
    {
        memset(midi_state_global.noteOn, 0, sizeof(midi_state_global.noteOn));
    }
    event_broadcast(EventTypeControl, &event);
}

// Publish a complete event. Without a live player, dispatch synchronously.
static void control_input_send(ControlEvent event)
{
    if (!control_queue_active)
    {
        control_input_dispatch(event);
        return;
    }
    ControlQueue *queue = &control_queue_global;
    size_t write = atomic_load_explicit(&queue->write, memory_order_relaxed);
    size_t used = write - atomic_load_explicit(&queue->read, memory_order_acquire);
    if (used == CONTROL_QUEUE_CAPACITY)
    {
        return; // The last queued event already releases all notes.
    }
    if (used == CONTROL_QUEUE_CAPACITY - 1 && event.key.type != ControlEventTypeAllNotesOff)
    {
        if (event.key.type != ControlEventTypeMidi || event.key.midi.type != MidiTypeNoteOff)
        {
            return;
        }
        event.key = (ControlEventKey){.type = ControlEventTypeAllNotesOff};
    }
    queue->events[write % CONTROL_QUEUE_CAPACITY] = event;
    atomic_store_explicit(&queue->write, write + 1, memory_order_release);
}

void control_input_keyboard(double time, int key)
{
    control_input_send((ControlEvent){.time = time, .key = {.type = ControlEventTypeKeyboard, .keyboard = key}});
}

void control_input_midi(double time, MidiType type, uint8_t channel, uint8_t data1, uint8_t data2)
{
    control_input_send(control_event_midi(time, type, channel, data1, data2));
}

void control_input_all_notes_off(void)
{
    control_input_send((ControlEvent){.key = {.type = ControlEventTypeAllNotesOff}});
}

// Take one snapshot per block. Events arriving during dispatch wait for the
// next block. The producer can reuse these slots only after we finish reading.
void control_queue_drain(void)
{
    ControlQueue *queue = &control_queue_global;
    size_t read = atomic_load_explicit(&queue->read, memory_order_relaxed);
    size_t end = atomic_load_explicit(&queue->write, memory_order_acquire);
    if (read == end)
    {
        return;
    }
    while (read != end)
    {
        control_input_dispatch(queue->events[read % CONTROL_QUEUE_CAPACITY]);
        read++;
    }
    atomic_store_explicit(&queue->read, read, memory_order_release);
}

// Start and stop only while the audio callback is idle.
void control_queue_start(void)
{
    control_queue_active = true;
}

void control_queue_stop(void)
{
    control_queue_active = false;
    // No more audio blocks. Discard unplayed events instead of running handlers here.
    atomic_store(&control_queue_global.read, atomic_load(&control_queue_global.write));
    memset(&midi_state_global, 0, sizeof(midi_state_global));
}

#endif // CSYNTH_CONTROL_QUEUE_H
