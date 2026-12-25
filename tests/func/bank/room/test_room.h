#include "../../../../src/func/bank/room/room.h"
#include "../../../../src/func/util/times.h"
#include "../../../util/test.h"

static void test_room_timing(size_t rate, double speed)
{
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamPitchTick] = 1.0 / (double)rate;
    Gen *left = gen_create(pitch_(speed, room(false)));
    Gen *right = gen_create(pitch_(speed, room(true)));
    Gen *clap = gen_create(pitch_(speed, in_room(true, impulse_create())));
    double tick = speed / (double)rate;
    size_t length = (size_t)round(.5 / tick);
    double tail = 0;
    for (size_t i = 0; i <= length; i++)
    {
        double time = (double)i * tick;
        double l = gen_eval(left, &eval);
        double r = gen_eval(right, &eval);
        assert(fabs(gen_eval(clap, &eval) - r) < 1e-10);
        if (i == 0)
        {
            assert_double_equal(l, 1);
            assert_double_equal(r, 1);
        }
        else if (time < .02)
        {
            assert_double_equal(l, i == ceil(.01113 / tick) ? .18 : 0);
            assert_double_equal(r, i == ceil(.01403 / tick) ? .18 : 0);
        }
        else if (i == length)
        {
            assert_double_equal(l, 0);
            assert_double_equal(r, 0);
        }
        else if (time > .45)
        {
            tail += fabs(l - r);
        }
    }
    assert(tail > 0);
    gen_free(clap);
    gen_free(left);
    gen_free(right);
    func_free();
}

void test_room(void)
{
    test_room_timing(44100, 1);
    test_room_timing(48000, 1);
    test_room_timing(48000, 2);
    test_room_timing(48000, .5);
}
