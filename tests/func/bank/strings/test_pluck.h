#include "../../../../src/func/bank/strings/pluck.h"
#include "../../../../src/func/gen/field.h"
#include "../../../util/test.h"

void test_pluck(void)
{
    Gen *fundamental = gen_create(pluck_weight_(1, .25));
    Gen *third = gen_create(pluck_weight_(3, .5));
    assert_double_equal(gen_eval(fundamental, NULL), 1);
    assert_double_equal(gen_eval(third, NULL), -1.0 / 3);

    // The second harmonic changes sign as the pluck crosses the midpoint.
    double position = 1.0 / 3;
    Gen *second = gen_create(pluck_weight(2, field(&position)));
    Eval eval = {.compute_flag = true};
    assert_double_equal(gen_eval(second, &eval), .5);
    position = .5;
    assert_double_equal(gen_eval(second, &eval), 0);
    position = 2.0 / 3;
    assert_double_equal(gen_eval(second, &eval), -.5);
    gen_free(fundamental);
    gen_free(third);
    gen_free(second);
    func_free();
}
