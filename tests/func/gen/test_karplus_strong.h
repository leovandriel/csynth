#include "../../../src/func/effect/loop.h"
#include "../../../src/func/gen/const.h"
#include "../../../src/func/gen/karplus_strong.h"
#include "../../util/test.h"

void test_karplus_strong_exact(void)
{
    Gen *gen = gen_create(karplus_strong_create(const_create(.2), const_create(.2)));
    assert_double_equal(gen_eval(gen, NULL), -0.1657808658808207);
    assert_double_equal(gen_eval(gen, NULL), 0.2821309923619489);
    assert_double_equal(gen_eval(gen, NULL), 0.2409750432587839);
    assert_double_equal(gen_eval(gen, NULL), 0.2436252445284819);
    assert_double_equal(gen_eval(gen, NULL), 0.1903687808971684);
    assert_double_equal(gen_eval(gen, NULL), 0.0290875316202821);
    assert_double_equal(gen_eval(gen, NULL), 0.1307765089051832);
    assert_double_equal(gen_eval(gen, NULL), 0.1211500719468165);
    assert_double_equal(gen_eval(gen, NULL), 0.1084985063564126);
    assert_double_equal(gen_eval(gen, NULL), 0.0548640781293626);
    assert_double_equal(gen_eval(gen, NULL), 0.0399660101313663);
    assert_double_equal(gen_eval(gen, NULL), 0.0629816452129999);
    gen_free(gen);
}

void test_karplus_strong_range(void)
{
    for (size_t i = 0; i < 100; i++)
    {
        Gen *gen = gen_create(karplus_strong_create(const_create(0.1), const_create(0.1)));
        assert_double_range(gen_eval(gen, NULL), -1.0, 1.0);
        gen_free(gen);
    }
}

static void test_karplus_strong_loop(void)
{
    Func *string = karplus_strong_create(const_create(.125), const_create(.001));
    Gen *loop = gen_create(loop_create(const_create(1.0 / 16), string));
    double first[16];
    for (size_t i = 0; i < ARRAY_SIZE(first); i++)
    {
        first[i] = gen_eval(loop, NULL);
    }
    KarplusStrongContext *context = loop->args[1]->context;
    double *samples = context->buffer.samples;
    assert_not_null(samples);
    for (size_t i = 0; i < 64; i++)
    {
        assert_double_equal(gen_eval(loop, NULL), first[i % ARRAY_SIZE(first)]);
        assert_ptr_equal(context->buffer.samples, samples);
    }
    gen_free(loop);
}

void test_karplus_strong(void)
{
    test_karplus_strong_exact();
    test_karplus_strong_range();
    test_karplus_strong_loop();
    Gen *empty = gen_create(karplus_strong_create(_(0), _(.2)));
    assert_double_equal(gen_eval(empty, NULL), 0);
    gen_free(empty);
    func_free();
}
