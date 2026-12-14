#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "../../src/ui/render_pipe.h"
#include "../../src/util/fourier.h"
#include "../util/test.h"

typedef struct
{
    uint32_t pixels[6];
    bool locked;
} TestImage;

static bool test_image_lock(uint32_t **buffer, size_t *pitch, void *context)
{
    TestImage *image = context;
    if (image->locked)
    {
        return true;
    }
    image->locked = true;
    *buffer = image->pixels;
    *pitch = 3;
    return false;
}

static void test_image_unlock(void *context)
{
    TestImage *image = context;
    assert(image->locked);
    image->locked = false;
}

void test_render_pipe(void)
{
    RenderPipe pipe = {.width = 2, .height = 2};
    TestImage image = {0};
    uint32_t *pixels = NULL;
    size_t pitch = 0;
    assert(render_pipe_lock(&pipe, &pixels, &pitch));
    render_pipe_set(&pipe, test_image_lock, test_image_unlock, &image);
    assert(!render_pipe_lock(&pipe, &pixels, &pitch));
    assert(image.locked);
    assert(render_pipe_lock(&pipe, &pixels, &pitch));

    // Start at column one of the ring. High frequencies go on top, leaving row padding untouched.
    double spectrum[] = {0, 1, .01, 0};
    fourier_to_rgb(spectrum, 1, pixels, pitch, pipe.width, pipe.height);
    render_pipe_unlock(&pipe);
    assert(!image.locked);
    uint32_t expected[] = {0xFF000000, 0xFFFFFFFF, 0, 0xFF808080, 0xFF000000, 0};
    assert_long_equal(memcmp(image.pixels, expected, sizeof(expected)), 0);

    render_pipe_unset(&pipe);
    assert(render_pipe_lock(&pipe, &pixels, &pitch));
    render_pipe_unlock(&pipe);
}
