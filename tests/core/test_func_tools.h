#include "../../src/core/func_tools.h"
#include "../../src/func/gen/const.h"
#include "../../src/func/time/times.h"
#include "../../src/io/sampler.h"
#include "../util/test.h"

void test_func_tools(void)
{
    FuncStat stat = func_stats(const_create(1));
    assert_long_equal(stat.count, 1);
    assert_long_equal(stat.items[0].count, 1);
    assert_string_equal(stat.items[0].name, "const_eval");

    // The description expands the ramp twice. The sampler builds it once.
    Func *ramp = share(sum(_(.125)));
    Func *pair = add(ramp, ramp);
    stat = func_stats(pair);
    size_t uses = 0;
    for (size_t i = 0; i < stat.count; i++)
    {
        uses += stat.items[i].count;
    }
    assert_long_equal(uses, 7);
    Sampler *sampler = sampler_create(8, ARGS_FUNC(pair));
    assert_long_equal(sampler_gen_count(sampler), 5);
    sampler_free(sampler);
    func_free();
}
