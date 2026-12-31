#ifndef CSYNTH_DEMO_SILK_H
#define CSYNTH_DEMO_SILK_H

#include "../../src/run/viz.h"

// Draw a twisting loop of light at successive moments, oldest first.
// The last bar of peaks controls how far each loop opens and how brightly it burns.
static void draw_silk(VizRender *view, const PanelView *row)
{
    enum
    {
        steps = 256
    };
    SDL_Point line[steps + 1];
    SDL_Renderer *r = view->renderer;
    SDL_Rect box = viz_render_panel_rect(view, row);
    int cx = box.x + box.w / 2, cy = box.y + box.h / 2;
    SDL_SetRenderDrawColor(r, 3, 2, 13, 255);
    SDL_RenderFillRect(r, &box);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);

    double level = 0, energy = 0;
    int next = (int)((row->column + 1) % PANEL_COLUMNS);
    for (int j = 0; j < PANEL_COLUMNS; j++)
    {
        PanelRange p = row->history[(next + j) % PANEL_COLUMNS];
        double peak = p.present ? fmin(1, fmax(p.high, -p.low)) : 0;
        // Smooth every column before thinning the trail to one loop in four.
        level += .07 * (peak - level);
        energy += .05 * (level - energy);
        if (j % 4 != 3)
        {
            continue;
        }
        double age = (double)(PANEL_COLUMNS - 1 - j) / PANEL_COLUMNS;
        double t = view->now - row->seconds * age;
        double hue = .48 * view->now + 5.2 * age;
        Uint8 red = (Uint8)(135 + 119 * cos(hue));
        Uint8 green = (Uint8)(119 + 117 * cos(hue + 2.1));
        Uint8 blue = (Uint8)(161 + 93 * cos(hue - 2.1));
        double light = (1 - age) * (14 + 213 * energy);
        Uint8 alpha = (Uint8)fmin(255, light * sqrt(view->scale));
        if (!alpha)
        {
            continue;
        }

        // Wind twice around the center, then tilt the loop out of the screen.
        double twist = .28 * view->now + age * 1.15;
        double tilt = .78 + .34 * sin(.79 * t);
        double scale = .29 + .20 * energy;
        for (int i = 0; i < steps; i++)
        {
            double u = i * 2 * PI / steps;
            double a = 3 * u + .71 * t;
            double b = 5 * u - 1.15 * t + 4 * age;
            double radius = .66 + .23 * cos(a) + (.07 + .23 * energy) * sin(b);
            double x = radius * cos(2 * u + twist) + .16 * sin(.83 * t) * cos(a);
            double y = radius * sin(2 * u + twist);
            double z = .47 * sin(a) + .15 * cos(b);
            line[i] = (SDL_Point){cx + (int)round(box.w * scale * x), cy + (int)round(box.h * scale * (y * cos(tilt) + z * sin(tilt)))};
        }
        line[steps] = line[0];
        SDL_SetRenderDrawColor(r, red, green, blue, alpha);
        SDL_RenderDrawLines(r, line, steps + 1);

        // Scatter a faint second pass around the ribbon for a halo.
        int dx = (int)round(.032 * box.h * sin(9.75 * j));
        int dy = (int)round(.032 * box.h * cos(9.75 * j));
        for (int i = 0; i <= steps; i++)
        {
            line[i].x += dx;
            line[i].y += dy;
        }
        SDL_SetRenderDrawColor(r, red, green, blue, alpha / 5);
        SDL_RenderDrawLines(r, line, steps + 1);
    }
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
}

#endif // CSYNTH_DEMO_SILK_H
