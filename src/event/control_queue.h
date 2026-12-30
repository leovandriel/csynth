#ifndef CSYNTH_CONTROL_QUEUE_H
#define CSYNTH_CONTROL_QUEUE_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// One producer (the run loop) and one consumer (the audio callback).
#define CONTROL_QUEUE_CAPACITY 2048
#define CONTROL_QUEUE_RELEASES 16

// Resolve the destination before enqueueing. The queue only carries
// the operation and its small, fixed-size payload.
typedef struct ControlMessage
{
    void *target;
    void (*apply)(const struct ControlMessage *);
    uint8_t type, key, value;
} ControlMessage;

typedef struct
{
    ControlMessage messages[CONTROL_QUEUE_CAPACITY];
    atomic_size_t write;
    atomic_size_t read;
} ControlQueue;

static ControlQueue control_queue_global;
static bool control_queue_active; // Only accessed by the run loop.

// A target belongs to the caller until playback stops. Without a live
// player the caller is already on the rendering thread.
static inline bool control_queue_send(ControlMessage message, bool release)
{
    if (!control_queue_active)
    {
        message.apply(&message);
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
            if (last->apply != message.apply)
            {
                break;
            }
            if (last->target == message.target)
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
        const ControlMessage *message = &queue->messages[read % CONTROL_QUEUE_CAPACITY];
        message->apply(message);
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
}

#endif // CSYNTH_CONTROL_QUEUE_H
