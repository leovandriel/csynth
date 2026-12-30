#include "../../src/ui/viz_render.h"
#include "../util/test.h"

void test_viz_render(void)
{
    assert_long_equal(viz_render_glyph(' '), 0);
    for (int c = '!'; c <= '~'; c++)
    {
        assert(viz_render_glyph(c) && viz_render_glyph(c) <= 0xffffff);
    }
    assert(viz_render_glyph('a') != viz_render_glyph('A'));
    assert_long_equal(viz_render_glyph('\n'), viz_render_glyph('?'));
    assert_long_equal(viz_render_glyph(127), viz_render_glyph('?'));
    assert_long_equal(viz_render_glyph(255), viz_render_glyph('?'));

    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL_setenv("SDL_RENDER_DRIVER", "software", 1);
    assert_long_equal(SDL_InitSubSystem(SDL_INIT_VIDEO), 0);
    VizRender view = {.page_count = 1, .count = 1};
    view.pages = calloc_(1, sizeof(VizPage));
    view.pages[0] = (VizPage){.end = 1, .seconds = 4};
    view.items = calloc_(1, sizeof(PanelView));
    view.items[0].panel = (VizPanel){.source.mix = true, .kind = PanelSpectrogram};
    view.items[0].box = (PanelBox){0, 0, 1, 1};
    assert_long_equal(panel_prepare(view.items, view.count, &view.bands), csErrorNone);
    assert_long_equal(viz_render_init(&view), csErrorNone);

    // A wrapped texture should meet at a single seam even at odd widths.
    uint32_t strip[VIZ_WIDTH], pixels[511];
    for (int i = 0; i < VIZ_WIDTH; i++)
    {
        strip[i] = i < VIZ_WIDTH / 2 ? 0xffff0000 : 0xff0000ff;
    }
    SDL_Rect source = {0, 0, VIZ_WIDTH, 1}, dest = {0, 0, 511, 1};
    assert_long_equal(SDL_UpdateTexture(view.traces, &source, strip, sizeof(strip)), 0);
    viz_render_scroll(view.renderer, view.traces, VIZ_WIDTH / 2, VIZ_WIDTH, 0, 1, dest);
    assert_long_equal(SDL_RenderReadPixels(view.renderer, &dest, SDL_PIXELFORMAT_ARGB8888, pixels, sizeof(pixels)), 0);
    assert_long_equal(pixels[255], 0xff0000ff);
    assert_long_equal(pixels[256], 0xffff0000);

    MonitorFrame frame = {.left = 100, .tick = 1.0 / SAMPLE_RATE};
    for (int i = 0; i < 512; i++)
    {
        viz_render_push(&view, i, frame);
    }
    assert(view.pages[0].used > 0);
    frame.discontinuity = true;
    viz_render_push(&view, 0, frame);
    assert_long_equal(view.pages[0].used, 0);
    assert_long_equal(view.items[0].window->offset, 1);
    assert_double_equal(view.items[0].window->samples[1], 0);
    viz_render_draw(&view);
    panel_free(view.items, view.count);
    viz_render_free(&view);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}
