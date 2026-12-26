#include "../../src/mem/buffer.h"
#include "../../src/mem/fill.h"
#include "../util/test.h"

static void test_same(void)
{
    Buffer buffer = {.filler = fill_inc};
    size_t index = 0;
    assert_long_equal(buffer_resize(&buffer, 2, &index), csErrorNone);
    assert_long_equal(index, 0);
    buffer.samples[0] = 101;
    buffer.samples[1] = 102;
    index = 3;
    assert_long_equal(buffer_resize(&buffer, 2, &index), csErrorNone);
    assert_long_equal(index, 3);
    assert_not_null(buffer.samples);
    assert_long_equal(buffer.size, 2);
    assert_long_equal(buffer.capacity, 2);
    assert_long_equal(buffer.samples[0], 101);
    assert_long_equal(buffer.samples[1], 102);
    buffer_free(&buffer);
}

static void test_from_zero(void)
{
    Buffer buffer = {.filler = fill_inc};
    size_t index = 3;
    assert_long_equal(buffer_resize(&buffer, 2, &index), csErrorNone);
    assert_long_equal(index, 0);
    assert_not_null(buffer.samples);
    assert_long_equal(buffer.size, 2);
    assert_long_equal(buffer.capacity, 2);
    assert_long_equal(buffer.samples[0], 0);
    assert_long_equal(buffer.samples[1], 1);
    buffer_free(&buffer);
}

static void test_to_zero(void)
{
    Buffer buffer = {.filler = fill_inc};
    size_t index = 0;
    assert_long_equal(buffer_resize(&buffer, 2, &index), csErrorNone);
    assert_long_equal(index, 0);
    buffer.samples[0] = 1;
    buffer.samples[1] = 2;
    index = 3;
    assert_long_equal(buffer_resize(&buffer, 0, &index), csErrorNone);
    assert_long_equal(index, 0);
    assert_null(buffer.samples);
    assert_long_equal(buffer.size, 0);
    assert_long_equal(buffer.capacity, 0);
    buffer_free(&buffer);
}

static void test_up(void)
{
    for (size_t i = 0; i < 2; i++)
    {
        Buffer buffer = {.filler = fill_inc};
        size_t index = 0;
        assert_long_equal(buffer_resize(&buffer, 2, &index), csErrorNone);
        assert_long_equal(index, 0);
        buffer.samples[0] = 101;
        buffer.samples[1] = 102;
        index = i;
        assert_long_equal(buffer_resize(&buffer, 4, &index), csErrorNone);
        assert_long_equal(index, i);
        assert_not_null(buffer.samples);
        assert_long_equal(buffer.size, 4);
        assert_long_equal(buffer.capacity, 8);
        double samples[] = {0, 101, 1, 1, 101, 2, 102, 102};
        assert_long_equal(buffer.samples[0], samples[i]);
        assert_long_equal(buffer.samples[1], samples[i + 2]);
        assert_long_equal(buffer.samples[2], samples[i + 4]);
        assert_long_equal(buffer.samples[3], samples[i + 6]);
        buffer_free(&buffer);
    }
}

static void test_down(void)
{
    // The cursor points to the oldest sample. Keep the newest samples in order.
    const size_t original = 10;
    for (size_t size = 1; size < original; size++)
    {
        for (size_t cursor = 0; cursor < original; cursor++)
        {
            Buffer buffer = {.filler = fill_inc};
            size_t index = 0;
            assert_long_equal(buffer_resize(&buffer, original, &index), csErrorNone);
            index = cursor;
            assert_long_equal(buffer_resize(&buffer, size, &index), csErrorNone);
            assert_long_equal(index, cursor % size);
            assert_long_equal(buffer.size, size);
            assert_long_equal(buffer.capacity, original);
            for (size_t i = 0; i < size; i++)
            {
                size_t source = (cursor + original - size + i) % original;
                assert_double_equal(buffer.samples[(index + i) % size], source);
            }
            buffer_free(&buffer);
        }
    }
}

static void test_reset(void)
{
    Buffer buffer = {0};
    size_t index = 0;
    assert_long_equal(buffer_resize(&buffer, 4, &index), csErrorNone);
    double *samples = buffer.samples;
    samples[0] = 123;
    index = 3;
    buffer_reset(&buffer, &index);
    assert_long_equal(buffer.size, 0);
    assert_long_equal(index, 0);
    assert_long_equal(buffer_resize(&buffer, 2, &index), csErrorNone);
    assert_ptr_equal(buffer.samples, samples);
    assert_double_equal(buffer.samples[0], 0);
    buffer_reset(&buffer, &index);
    buffer.filler = fill_inc;
    assert_long_equal(buffer_resize(&buffer, 8, &index), csErrorNone);
    assert_long_equal(buffer.size, 8);
    assert_double_equal(buffer.samples[7], 7);
    buffer_free(&buffer);
}

void test_buffer(void)
{
    assert_long_equal(buffer_sample_count(1, .26), 3);
    assert_long_equal(buffer_sample_count(1, 0), 0);
    assert_long_equal(buffer_sample_count(1, -.1), 0);
    assert_long_equal(buffer_sample_count(-.5, .1), 0);
    assert_long_equal(buffer_sample_count(1, DBL_MIN), 0);
    assert_long_equal(buffer_sample_count(NAN, .1), 0);
    test_reset();
    test_same();
    test_from_zero();
    test_to_zero();
    test_up();
    test_down();
}
