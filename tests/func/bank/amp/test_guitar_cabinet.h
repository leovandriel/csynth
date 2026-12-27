#include "../../../../src/func/bank/amp/guitar_cabinet.h"
#include "../../../util/test.h"

static double cabinet_gain(int rate, double hz)
{
    Gen *tone = gen_create(guitar_cabinet(sine_(hz)));
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamPitchTick] = 1.0 / rate;
    double peak = 0;
    for (int i = 0; i < rate / 10; i++)
    {
        double sample = gen_eval(tone, &eval);
        eval.compute_flag = false;
        if (i >= rate / 20)
        {
            peak = fmax(peak, fabs(sample));
        }
    }
    gen_free(tone);
    func_free();
    return peak;
}

static void test_guitar_cabinet_rate(int rate)
{
    // Reject rumble and fizz while keeping the attack clear.
    assert(cabinet_gain(rate, 40) < .15);
    assert(cabinet_gain(rate, 10000) < .25);
    assert(cabinet_gain(rate, 3100) > cabinet_gain(rate, 1450));
}

void test_guitar_cabinet(void) { test_sample_rates(test_guitar_cabinet_rate); }
