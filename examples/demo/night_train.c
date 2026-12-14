//usr/bin/gcc "$0" -o bin/night_train -Wall -Wextra -O3 -lm -lportaudio && ./bin/night_train "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/play.h"

#define DRIFT_SEED 96

// One bar at 96 bpm. Leave out the last two plucks for a little space.
static func bar(func bass, func low, func middle, func high, func reply)
{
    func swell = adsr_(.08, .5, .45, .65, 2.5, sine(bass));
    func a = karplus_strong_(low, .45);
    func b = delay_(.625, karplus_strong_(middle, .35));
    func c = high ? delay_(.9375, karplus_strong_(high, .5)) : ZERO;
    func d = reply ? delay_(1.875, karplus_strong_(reply, .35)) : ZERO;
    return add(mul_(.4, swell), mul_(.45, add(a, b, c, d)));
}

typedef struct
{
    Random random;
    size_t position;
    size_t version;
} Drift;

static double drift_eval(__U size_t count, Gen **args, Eval *eval,
                         void *context)
{
    Drift *state = context;
    return gen_eval(args[state->version], eval);
}

// At each four-bar boundary every bar draws the same number, on both channels.
// Only the chosen bar changes. The others remember what they were playing.
static void drift_reset(void *context, __U const void *initial)
{
    Drift *state = context;
    if (random_unsigned_long(&state->random) % 4 == state->position)
    {
        state->version = (state->version + 1) % 4;
    }
}

static func drift(size_t position, func home, func lift, func turn, func rest)
{
    Drift state = {.random = random_create(DRIFT_SEED), .position = position};
    func voice = func_create(NULL, drift_eval, NULL, NULL, sizeof(Drift), &state,
                             FuncFlagNone, home, lift, turn, rest);
    return func_with_reset(voice, drift_reset);
}

int main(void)
{
    func first = drift(0,
                       bar(D2, A3, E4, F4, E4),
                       bar(D2, A3, E4, F4, A4),
                       bar(D2, F3, C4, E4, C5),
                       bar(D2, A3, E4, NULL, NULL));
    func second = drift(1,
                        bar(Bb1, A3, D4, F4, D4),
                        bar(Bb1, A3, D4, F4, C5),
                        bar(G2, Bb3, D4, F4, A4),
                        bar(G2, D4, A4, NULL, NULL));
    func third = drift(2,
                       bar(F2, C4, E4, A4, E4),
                       bar(F2, C4, E4, A4, G4),
                       bar(A2, C4, G4, A4, E5),
                       bar(F2, C4, A4, NULL, NULL));
    func fourth = drift(3,
                        bar(C2, G3, D4, E4, D4),
                        bar(C2, G3, D4, E4, G4),
                        bar(C2, Bb3, D4, G4, E4),
                        bar(C2, G3, D4, NULL, NULL));

    // Let the echoes cross the bar lines, with a different spacing on each side.
    func chords = seq_loop_(2.5, first, second, third, fourth);
    func left = reverb_(.46875, .35, chords);
    func right = reverb_(.625, .3, chords);
    return play_stereo(left, right);
}
