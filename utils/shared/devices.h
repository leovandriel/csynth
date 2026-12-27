#ifndef CSYNTH_SHARED_DEVICES_H
#define CSYNTH_SHARED_DEVICES_H

#include "./directory.h"

#if __has_include(<portaudio.h>)
#define HAVE_AUDIO 1
#else
#define HAVE_AUDIO 0
#endif
#if __has_include(<portmidi.h>)
#define HAVE_MIDI 1
#else
#define HAVE_MIDI 0
#endif
#if __has_include(<SDL2/SDL.h>)
#define HAVE_SDL 1
#else
#define HAVE_SDL 0
#endif

// Tests and lint use the same list of headers that need each optional library.
static struct
{
    const char *name;
    char *flag;
    int available;
    int missing;
    const char *const *headers;
} devices[] = {
    {
        "PortAudio",
        "-lportaudio",
        HAVE_AUDIO,
        0,
        (const char *[]){
            "./src/io/player.h",
            "./src/run/cli.h",
            "./src/run/player_run.h",
            "./src/run/perf.h",
            "./src/run/play.h",
            "./src/run/play_keyboard.h",
            "./src/run/midi_run.h",
            "./src/run/screen_run.h",
            "./src/run/viz.h",
            "./tests/io/test_player.h",
            "./tests/run/test_cli.h",
            "./tests/run/test_player_run.h",
            "./tests/run/test_perf.h",
            "./tests/run/test_midi_run.h",
            "./tests/run/test_screen_run.h",
            "./tests/run/test_viz.h",
            NULL,
        },
    },
    {
        "PortMidi",
        "-lportmidi",
        HAVE_MIDI,
        0,
        (const char *[]){
            "./src/ui/midi.h",
            "./src/run/midi_run.h",
            "./tests/ui/test_midi.h",
            "./tests/run/test_midi_run.h",
            NULL,
        },
    },
    {
        "SDL2",
        "-lSDL2",
        HAVE_SDL,
        0,
        (const char *[]){
            "./src/ui/screen.h",
            "./src/ui/viz_render.h",
            "./src/run/screen_run.h",
            "./src/run/viz.h",
            "./tests/ui/test_screen.h",
            "./tests/ui/test_viz_render.h",
            "./tests/run/test_screen_run.h",
            "./tests/run/test_viz.h",
            NULL,
        },
    },
};

#define DEVICE_COUNT (sizeof(devices) / sizeof(*devices))

// Return -1 if a dependency is missing. Only tests need the linker flags.
static int device_flags(const char *path, const char *line, char **flags)
{
    int count = 0, skip = 0;
    for (size_t i = 0; i < DEVICE_COUNT; i++)
    {
        const char *const *header = devices[i].headers;
        while (*header && strcmp(path, *header))
        {
            header++;
        }
        if (*header || (line && has_suffix(path, ".c") && strstr(line, devices[i].flag)))
        {
            if (!devices[i].available)
            {
                devices[i].missing = 1;
                skip = 1;
            }
            else if (flags)
            {
                flags[count++] = devices[i].flag;
            }
        }
    }
    return skip ? -1 : count;
}

static void report_skipped(const char *tool, size_t skipped)
{
    fprintf(stderr, "%s skipped %zu file%s. Missing headers for", tool, skipped, skipped == 1 ? "" : "s");
    for (size_t i = 0; i < DEVICE_COUNT; i++)
    {
        if (devices[i].missing)
        {
            fprintf(stderr, " %s", devices[i].name);
        }
    }
    fputc('\n', stderr);
}

#endif // CSYNTH_SHARED_DEVICES_H
