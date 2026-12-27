#ifndef CSYNTH_DEF_H
#define CSYNTH_DEF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define __U __attribute__((unused))

typedef struct Func Func;
typedef Func *func;
typedef struct Gen Gen;

typedef enum
{
    /** @brief No flags. */
    FuncFlagNone = 0,
    /** @brief Do not propagate reset to arguments. */
    FuncFlagStopReset = 1 << 1,
    /** @brief Do not reset context. */
    FuncFlagSkipReset = 1 << 2,
    /** @brief Reserved for share_create. Its single input becomes a sampler source. */
    FuncFlagShared = 1 << 3,
    /** @brief Inputs run ahead of the sampler and cannot read shared samples. */
    FuncFlagReadAhead = 1 << 4,
} FuncFlag;

typedef enum
{
    EvalParamNone = 0,
    EvalParamVelocity, // Note velocity in [0, 1] while evaluating a voice.
    EvalParamDisplayTick,
    EvalParamPitchTick,
    EvalParamTempoTick,
    EvalParamSustainTick,
    EvalParamLength // last
} EvalParam;

/**
 * @brief Evaluation state, passed in the generator by the sampler.
 */
typedef struct
{
    /** @brief Wall time in seconds. */
    double wall_time;
    /** @brief Wall time delta, in seconds. */
    double wall_tick;
    /** @brief Compute time in seconds. */
    double compute_time;
    /** @brief Compute time delta, in seconds. */
    double compute_tick;
    /** @brief Flag indicating this round expensive computation can be done. */
    bool compute_flag;
    /** @brief Parameters for evaluation, i.e. variable passed upstream. */
    double params[EvalParamLength];
    /** @brief Generation counter. */
    size_t gen_count;
} Eval;

typedef double (*eval_callback)(size_t count, Gen **args, Eval *eval, void *context);
typedef int (*init_callback)(size_t count, Gen **args, void *context);
typedef void (*reset_callback)(void *context, const void *initial);
typedef void (*free_callback)(size_t count, void *context);
typedef void (*cleanup_callback)(void *initial);

/**
 * @brief Represents a function (R -> Rn) that takes one or more inputs and
 * outputs a single value.
 */
struct Func
{
    /** @brief Function arguments. */
    Func **args;
    /** @brief Function argument count. */
    size_t count;
    /** @brief Function context size. */
    size_t size;
    /** @brief Function context initial value, used for reset. */
    void *initial;
    /** @brief Invoked once during generator initialization. */
    init_callback init_cb;
    /** @brief Invoked for every eval cycle, i.e. for every sample. */
    eval_callback eval_cb;
    /** @brief Optional replacement for restoring the context by value. */
    reset_callback reset_cb;
    /** @brief Invoked once for every generator. */
    free_callback free_cb;
    /** @brief Invoked once to cleanup function. */
    cleanup_callback cleanup_cb;
    /** @brief Function flags. */
    uint32_t flags;
    /** @brief Next function in linked list. */
    Func *next;
    /** @brief Function name, for display in func tool. */
    const char *name;
    /** @brief Function arguments names, separated by comma. */
    const char *arg_names;
};

/**
 * @brief Generator, representing an evaluation instance of a function.
 */
struct Gen
{
    /** @brief Function to sample. */
    Func *func;
    /** @brief Number of argument slots allocated for this instance. */
    size_t count;
    /** @brief Function input arguments. */
    Gen **args;
    /** @brief Function context, to be passed in during evaluation. */
    void *context;
    /** @brief The state to which to restore context upon reset. */
    void *reset;
};

#endif // CSYNTH_DEF_H
