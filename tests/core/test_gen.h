#include "../../src/core/gen.h"
#include "../../src/func/gen/const.h"
#include "../../src/func/gen/param.h"
#include "../../src/func/gen/sine.h"
#include "../../src/func/op/mul.h"
#include "../../src/func/op/sum.h"
#include "../util/test.h"

void test_gen_count(void)
{
    Func *input = mul_create(ARGS_FUNC(const_create(0.5), sine_create(const_create(0.1))));
    Gen *gen = gen_create(input);
    Eval eval = {0};
    assert_long_equal(eval.gen_count, 0);
    gen_eval(gen, &eval);
    assert_long_equal(eval.gen_count, 4);
    gen_eval(gen, &eval);
    assert_long_equal(eval.gen_count, 8);
    gen_free(gen);
}

static int test_gen_released;

static void test_gen_release(CS_UNUSED size_t count, CS_UNUSED void *context)
{
    test_gen_released++;
}

static int test_gen_fail(CS_UNUSED size_t count, CS_UNUSED Gen **args, CS_UNUSED void *context)
{
    return csErrorInit;
}

static void test_gen_failed_init(void)
{
    // Only successfully initialized children own resources to release.
    Func child = {.free_cb = test_gen_release};
    Func failed = {.init_cb = test_gen_fail, .free_cb = test_gen_release, .size = sizeof(double)};
    Func *args[] = {&child, &failed};
    Func parent = {.count = ARRAY_SIZE(args), .args = args, .free_cb = test_gen_release};
    logger_set_level(LoggerLevelMute);
    test_gen_released = 0;
    assert_null(gen_create(&parent));
    assert_long_equal(test_gen_released, 1);

    args[1] = NULL;
    assert_null(gen_create(&parent));
    assert_long_equal(test_gen_released, 2);

    parent.count = 1;
    parent.init_cb = test_gen_fail;
    assert_null(gen_create(&parent));
    assert_long_equal(test_gen_released, 3);
}

// A different scope policy. Inside the first argument, the second names
// the previous output. The seed itself runs once, in the enclosing scope.
typedef struct
{
    bool started;
    double previous;
} Feedback;

static double *feedback_scope(const Scope *scope, Func *name)
{
    Gen *gen = scope->owner;
    Feedback *state = gen->context;
    if (scope->child == 0 && name == gen->func->args[1])
    {
        return &state->previous;
    }
    return NULL;
}

static double feedback_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context)
{
    Feedback *state = context;
    if (!state->started)
    {
        state->previous = gen_eval(args[1], eval);
        state->started = true;
    }
    state->previous = gen_eval(args[0], eval);
    return state->previous;
}

static void test_gen_scope(void)
{
    Func *seed = const_create(1);
    Func *body = mul_create(ARGS_FUNC(seed, const_create(.5)));
    Func *feedback = func_create(NULL, feedback_eval, NULL, NULL, sizeof(Feedback), NULL, FuncFlagNone, body, seed);
    func_with_scope(feedback, feedback_scope);
    Gen *a = gen_create(feedback);
    Gen *b = gen_create(feedback);
    assert_double_equal(gen_eval(a, NULL), .5);
    assert_double_equal(gen_eval(a, NULL), .25);
    assert_double_equal(gen_eval(b, NULL), .5);
    gen_reset(a);
    assert_double_equal(gen_eval(a, NULL), .5);
    assert_double_equal(gen_eval(b, NULL), .25);
    assert_double_equal(gen_eval(b, NULL), .125);
    gen_free(a);
    gen_free(b);
    func_free();
}

void test_gen(void)
{
    test_gen_scope();
    test_gen_count();
    test_gen_failed_init();
    assert_null(gen_create(NULL));

    // Reusing a function in a patch must give each branch an independent clock.
    Func *ramp = sum_create(const_create(1));
    Gen *pair = gen_create(mul_create(ARGS_FUNC(ramp, ramp)));
    assert_long_equal(gen_count(pair), 5);
    assert_double_equal(gen_eval(pair, NULL), 0);
    assert_double_equal(gen_eval(pair, NULL), 1);
    gen_reset(pair->args[0]);
    assert_double_equal(gen_eval(pair, NULL), 0);
    assert_double_equal(gen_eval(pair, NULL), 3);
    gen_reset(pair);
    assert_double_equal(gen_eval(pair, NULL), 0);
    assert_double_equal(gen_eval(pair, NULL), 1);
    gen_free(pair);
    func_free();
}
