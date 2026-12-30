//usr/bin/gcc "$0" -o bin/demo_voices -Wall -Wextra -O3 -lm -lportaudio -lportmidi -lSDL2 && ./bin/demo_voices "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/midi_run.h"
#include "../../src/run/play.h"
#include "../../src/run/viz.h"

typedef struct
{
    MidiChannels channels;
    double next;
    size_t step;
} Demo;

// Hold a chord one key at a time, then release the keys in reverse order.
static csRunOrError demo_tick(void *context)
{
    Demo *demo = context;
    double now = time_sec();
    if (now >= demo->next)
    {
        static const int chord[] = {60, 64, 67, 71};
        size_t i = demo->step;
        bool press = i < ARRAY_SIZE(chord);
        int key = chord[press ? i : 2 * ARRAY_SIZE(chord) - 1 - i];
        midi_input_send(&demo->channels, press ? MidiTypeNoteOn : MidiTypeNoteOff, 0, key, press ? 92 : 0);
        demo->step = (i + 1) % (2 * ARRAY_SIZE(chord));
        demo->next = now + .5;
    }
    return (csRunOrError){.run = csContinue};
}

int main(int argc, char **argv)
{
    static Trace bass_trace, piano_trace;
    Midi keys = {0};
    func bass = observe(&bass_trace, mono(&keys, bass_sub_color_(C2, 0)));
    func piano = observe(&piano_trace, poly(&keys, 4, piano_electric(C4)));
    func song = add(mul_(.4, bass), mul_(.25, piano));

    RunLoop view = viz_time(4, spectrogram_(&bass_trace, "mono bass", 160), spectrogram_(&piano_trace, "piano - four voices", 640));
    Demo demo = {.channels.channel[1] = &keys};
    RunLoop input = argc > 1 && !strcmp(argv[1], "--demo")
                        ? (RunLoop){.tick = demo_tick, .context = &demo}
                        : midi(&keys);
    return play(song, input, view);
}
