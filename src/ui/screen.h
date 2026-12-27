#ifndef CSYNTH_SCREEN_H
#define CSYNTH_SCREEN_H

#include <SDL2/SDL.h>
#include <limits.h>
#include <pthread.h>

#include "../event/control_queue.h"
#include "../util/time.h"
#include "./render_pipe.h"

#define SCREEN_FPS 120
#define EXIT_KEY '\e' // ESC key

typedef struct
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    SDL_Event event;
    uint32_t *buffer;
    size_t pitch;
    pthread_mutex_t mutex;
    RenderPipe *pipe;
    double start;
} ScreenContext;

bool screen_lock(uint32_t **buffer, size_t *pitch, void *context_)
{
    ScreenContext *context = (ScreenContext *)context_;
    *pitch = context->pitch;
    *buffer = context->buffer;
    pthread_mutex_lock(&context->mutex);
    return false;
}

void screen_unlock(void *context_)
{
    ScreenContext *context = (ScreenContext *)context_;
    pthread_mutex_unlock(&context->mutex);
}

csError screen_init(ScreenContext *context)
{
    size_t width = context->pipe->width, height = context->pipe->height;
    if (!width || !height || width > INT_MAX / sizeof(uint32_t) || height > INT_MAX || height > SIZE_MAX / width / sizeof(uint32_t))
    {
        return csErrorInvalidArgument;
    }
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        return csErrorDisplay;
    }
    context->pitch = width * sizeof(uint32_t);
    context->buffer = calloc_(height, context->pitch);
    context->window = SDL_CreateWindow("csynth", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, (int)width, (int)height, SDL_WINDOW_SHOWN);
    context->renderer = context->window ? SDL_CreateRenderer(context->window, -1, SDL_RENDERER_ACCELERATED) : NULL;
    context->texture = context->renderer ? SDL_CreateTexture(context->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, (int)width, (int)height) : NULL;
    if (!context->buffer || !context->texture || pthread_mutex_init(&context->mutex, NULL))
    {
        free_(context->buffer);
        SDL_DestroyTexture(context->texture);
        SDL_DestroyRenderer(context->renderer);
        SDL_DestroyWindow(context->window);
        SDL_Quit();
        return csErrorDisplay;
    }
    render_pipe_set(context->pipe, screen_lock, screen_unlock, context);
    context->start = time_sec();
    return csErrorNone;
}

/** Draw a frame and return false when the user requests an exit. */
bool screen_update(ScreenContext *context)
{
    double time = time_sec();

    pthread_mutex_lock(&context->mutex);
    SDL_UpdateTexture(context->texture, NULL, context->buffer, (int)context->pitch);
    pthread_mutex_unlock(&context->mutex);
    SDL_RenderClear(context->renderer);
    SDL_RenderCopy(context->renderer, context->texture, NULL, NULL);
    SDL_RenderPresent(context->renderer);

    SDL_Event event = {0};
    while (SDL_PollEvent(&event))
    {
        switch (event.type)
        {
        case SDL_QUIT:
            return false;
        case SDL_KEYDOWN:
        {
            SDL_Keysym key = event.key.keysym;
            if (key.sym == EXIT_KEY || (key.mod & KMOD_CTRL && key.sym == SDLK_c))
            {
                return false;
            }
            else
            {
                control_input_keyboard(time - context->start, key.sym);
            }
            break;
        }
        default:
            break;
        }
    }

    double delta = time_sec() - time;
    if (delta < 1.0 / SCREEN_FPS)
    {
        time_sleep(1.0 / SCREEN_FPS - delta);
    }
    return true;
}

void screen_free(ScreenContext *context)
{
    render_pipe_unset(context->pipe);
    pthread_mutex_destroy(&context->mutex);
    free_(context->buffer);
    SDL_DestroyTexture(context->texture);
    SDL_DestroyRenderer(context->renderer);
    SDL_DestroyWindow(context->window);
    SDL_Quit();
}

#endif // CSYNTH_SCREEN_H
