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
    bool discontinuity;
    double tick;
} MonitorFrame;

typedef struct
{
    size_t start, count;
    bool discontinuity;
} MonitorBlock;

static struct
{
    atomic_bool active;
    atomic_size_t read, write;
    bool dropped; // Written and read only by the producer.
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
static MonitorBlock monitor_begin(size_t count)
{
    if (!count || !atomic_load_explicit(&monitor_global.active, memory_order_acquire))
    {
        return (MonitorBlock){0};
    }
    size_t write = atomic_load_explicit(&monitor_global.write, memory_order_relaxed);
    size_t used = write - atomic_load_explicit(&monitor_global.read, memory_order_acquire);
    bool gap = monitor_global.dropped;
    monitor_global.dropped = count > MONITOR_CAPACITY - used;
    if (monitor_global.dropped)
    {
        count = MONITOR_CAPACITY - used;
    }
    return (MonitorBlock){write, count, gap};
}

static void monitor_commit(MonitorBlock block, const sample_t *samples, size_t channels, double tick)
{
    if (!block.count)
    {
        return;
    }
    for (size_t i = 0; i < block.count; i++, samples += channels)
    {
        monitor_global.frames[(block.start + i) % MONITOR_CAPACITY] = (MonitorFrame){
            .left = samples[0], .right = channels > 1 ? samples[1] : samples[0], .discontinuity = !i && block.discontinuity, .tick = tick};
    }
    atomic_store_explicit(&monitor_global.write, block.start + block.count, memory_order_release);
}

void monitor_write(const sample_t *samples, size_t count, size_t channels)
{
    monitor_commit(monitor_begin(count), samples, channels, 1.0 / SAMPLE_RATE);
}

// Read the mix and any labels before handing these slots back to the player.
static MonitorBlock monitor_peek(void)
{
    size_t read = atomic_load_explicit(&monitor_global.read, memory_order_relaxed);
    size_t count = atomic_load_explicit(&monitor_global.write, memory_order_acquire) - read;
    return (MonitorBlock){.start = read, .count = count};
}

static void monitor_release(MonitorBlock block)
{
    atomic_store_explicit(&monitor_global.read, block.start + block.count, memory_order_release);
}

size_t monitor_read(MonitorFrame *frames, size_t capacity)
{
    MonitorBlock block = monitor_peek();
    size_t count = block.count;
    if (count > capacity)
    {
        count = capacity;
    }
    for (size_t i = 0; i < count; i++)
    {
        frames[i] = monitor_global.frames[(block.start + i) % MONITOR_CAPACITY];
    }
    block.count = count;
    monitor_release(block);
    return count;
}

#endif // CSYNTH_MONITOR_H
