#include "../../../src/func/comp/pattern.h"
#include "../../../src/func/gen/impulse.h"
#include "../../util/test.h"

void test_pattern(void)
{
    Gen *gen = gen_create(pattern_create("....", const_(.25), const_(0), impulse_create()));
    for (int i = 0; i < 16; i++)
    {
        assert_double_equal(gen_eval(gen, NULL), i % 4 == 0 ? 1 : 0);
    }
    gen_free(gen);
    // The hits in one bar get different offsets. Each render repeats the
    // same sequence of bars, even when the pattern is reset mid-bar.
    Func *pattern = pattern_seed_create(42, " ...", const_(.001), const_(.05), impulse_create());
    Gen *a = gen_create(pattern);
    Gen *b = gen_create(pattern);
    int first = 0, second = 0;
    for (int bar = 0; bar < 3; bar++)
    {
        int hits = 0;
        for (int i = 0; i < 3500; i++)
        {
            double sample = gen_eval(a, NULL);
            assert_double_equal(sample, gen_eval(b, NULL));
            if (sample)
            {
                if (hits == 0)
                {
                    first = i;
                }
                if (hits == 1)
                {
                    second = i;
                }
                hits++;
            }
        }
        assert_long_equal(hits, 3);
        assert(second - first != 1000);
        gen_reset(a);
        gen_reset(b);
    }
    gen_free(a);
    gen_free(b);
    func_free();
}
