#ifndef CSYNTH_MONITOR_H
#define CSYNTH_MONITOR_H

#include <stdatomic.h>

#include "./sampler.h"

// One live player publishes finished PCM blocks to one optional run-loop reader.
// Keep the storage alive even if the reader closes during a callback.
#define MONITOR_CAPACITY 8192

typedef struct
{
    sample_t left, right;
} MonitorFrame;

static struct
{
    atomic_bool active;
    atomic_size_t read, write;
    MonitorFrame frames[MONITOR_CAPACITY];
} monitor_global;

bool monitor_start(void)
{
    if (atomic_load(&monitor_global.active))
    {
        return false;
    }
    atomic_store(&monitor_global.read, atomic_load(&monitor_global.write));
    atomic_store(&monitor_global.active, true);
    return true;
}

void monitor_stop(void) { atomic_store(&monitor_global.active, false); }

// Never wait for the reader. Drop excess frames when the display falls behind.
void monitor_write(const sample_t *samples, size_t count, size_t channels)
{
    if (!atomic_load_explicit(&monitor_global.active, memory_order_acquire))
    {
        return;
    }
    size_t write = atomic_load_explicit(&monitor_global.write, memory_order_relaxed);
    size_t used = write - atomic_load_explicit(&monitor_global.read, memory_order_acquire);
    if (count > MONITOR_CAPACITY - used)
    {
        count = MONITOR_CAPACITY - used;
    }
    for (size_t i = 0; i < count; i++, samples += channels)
    {
        monitor_global.frames[(write + i) % MONITOR_CAPACITY] = (MonitorFrame){samples[0], channels > 1 ? samples[1] : samples[0]};
    }
    atomic_store_explicit(&monitor_global.write, write + count, memory_order_release);
}

size_t monitor_read(MonitorFrame *frames, size_t capacity)
{
    size_t read = atomic_load_explicit(&monitor_global.read, memory_order_relaxed);
    size_t count = atomic_load_explicit(&monitor_global.write, memory_order_acquire) - read;
    if (count > capacity)
    {
        count = capacity;
    }
    for (size_t i = 0; i < count; i++)
    {
        frames[i] = monitor_global.frames[(read + i) % MONITOR_CAPACITY];
    }
    atomic_store_explicit(&monitor_global.read, read + count, memory_order_release);
    return count;
}

#endif // CSYNTH_MONITOR_H
