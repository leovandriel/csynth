#ifndef CSYNTH_CONTROL_QUEUE_H
#define CSYNTH_CONTROL_QUEUE_H

#include <stdatomic.h>

#include "./control_event.h"
#include "./midi_state.h"
#include <string.h>

// One producer (the run loop) and one consumer (the audio callback).
#define CONTROL_QUEUE_CAPACITY 2048
#define CONTROL_QUEUE_RELEASES 16

typedef struct
{
    ControlEvent event;
    control_handle_event apply;
    void *target;
} ControlMessage;

typedef struct
{
    ControlMessage messages[CONTROL_QUEUE_CAPACITY];
    atomic_size_t write;
    atomic_size_t read;
} ControlQueue;

static ControlQueue control_queue_global;
static bool control_queue_active; // Only accessed by the run loop.

static void control_queue_dispatch(ControlMessage message)
{
    if (message.target)
    {
        message.apply(&message.event, message.target);
    }
    event_broadcast(EventTypeControl, &message.event);
}

// A target belongs to the caller until playback stops. Without a live
// player the caller is already on the rendering thread.
static inline bool control_queue_send(ControlMessage message, bool release)
{
    if (!control_queue_active)
    {
        control_queue_dispatch(message);
        return true;
    }
    ControlQueue *queue = &control_queue_global;
    size_t write = atomic_load_explicit(&queue->write, memory_order_relaxed);
    size_t used = write - atomic_load_explicit(&queue->read, memory_order_acquire);
    if (used >= CONTROL_QUEUE_CAPACITY - CONTROL_QUEUE_RELEASES)
    {
        // Keep room for one emergency release per destination. Repeated
        // releases for a single destination must not crowd out the others.
        if (!release)
        {
            return false;
        }
        for (size_t i = 1; i <= CONTROL_QUEUE_RELEASES; i++)
        {
            const ControlMessage *last = &queue->messages[(write - i) % CONTROL_QUEUE_CAPACITY];
            if (last->event.key.type != message.event.key.type)
            {
                break;
            }
            if (last->target == message.target && last->apply == message.apply)
            {
                return true;
            }
        }
        if (used == CONTROL_QUEUE_CAPACITY)
        {
            return false;
        }
    }
    queue->messages[write % CONTROL_QUEUE_CAPACITY] = message;
    atomic_store_explicit(&queue->write, write + 1, memory_order_release);
    return true;
}

static void control_input_apply(ControlEvent *event, __U void *target)
{
    if (event->key.type == ControlEventTypeMidi)
    {
        MidiKey key = event->key.midi;
        midi_state_set(key.type, key.channel, key.data1, key.data2);
    }
    else if (event->key.type == ControlEventTypeAllNotesOff)
    {
        memset(midi_state_global.noteOn, 0, sizeof(midi_state_global.noteOn));
    }
}

void control_input_all_notes_off(void)
{
    ControlEvent event = {.key = {.type = ControlEventTypeAllNotesOff}};
    control_queue_send((ControlMessage){event, control_input_apply, &midi_state_global}, true);
}

void control_input_midi(double time, MidiType type, uint8_t channel, uint8_t data1, uint8_t data2)
{
    ControlEvent event = control_event_midi(time, type, channel, data1, data2);
    if (!control_queue_send((ControlMessage){event, control_input_apply, &midi_state_global}, false) && event.key.midi.type == MidiTypeNoteOff)
    {
        control_input_all_notes_off();
    }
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
        control_queue_dispatch(queue->messages[read % CONTROL_QUEUE_CAPACITY]);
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
