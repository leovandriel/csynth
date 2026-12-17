#include "../../../../src/func/bank/room/studio.h"
#include "../../../util/test.h"

void test_studio(void)
{
    // The supplied tick also works without a sampler. Reset replays the same tail.
    Func *response = studio_create(_(1.0 / 48000), false, 42);
    Gen *gen = gen_create(response);
    Gen *replay = gen_create(response);
    for (size_t i = 0; i < 4800; i++)
    {
        gen_eval(gen, NULL);
    }
    gen_reset(gen);
    for (size_t i = 0; i < 4800; i++)
    {
        assert_double_equal(gen_eval(gen, NULL), gen_eval(replay, NULL));
    }
    gen_free(gen);
    gen_free(replay);
    func_free();
}
