#include "../../../src/func/gen/const.h"
#include "../../../src/func/gen/waveguide.h"
#include "../../util/test.h"

void test_waveguide(void)
{
    // Moving the pickup to either end silences the output while the string rings on.
    Waveguide ringing = {.displacement = 1};
    waveguide_excite(&ringing, .16, 1);
    Waveguide muted = ringing;
    for (int i = 0; i < 350; i++)
    {
        waveguide_next(&ringing, 440, .01, .2);
        assert_double_equal(waveguide_next(&muted, 440, .01, i < 175 ? 0 : 1), 0);
    }
    for (int i = 0; i < 100; i++)
    {
        assert_double_equal(waveguide_next(&muted, 440, .01, .2), waveguide_next(&ringing, 440, .01, .2));
    }

    // A lossless wave repeats after one turn. The generator owns the initial wave.
    Waveguide wave = {.displacement = 1};
    waveguide_excite(&wave, .25, 1);
    Gen *gen = gen_create(waveguide_create(_(1), _(.125), _(.25), &wave));
    waveguide_excite(&wave, .25, -1);
    double cycle[8];
    for (size_t i = 0; i < ARRAY_SIZE(cycle); i++)
    {
        cycle[i] = gen_eval(gen, NULL);
    }
    assert_double_equal(cycle[7], 1);
    for (size_t i = 0; i < ARRAY_SIZE(cycle); i++)
    {
        assert_double_equal(gen_eval(gen, NULL), cycle[i]);
    }
    gen_free(gen);
    func_free();
}
