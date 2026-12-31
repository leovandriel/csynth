#ifndef CSYNTH_PRINT_H
#define CSYNTH_PRINT_H

#include <stdio.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/error.h"

/** @see print_create */
typedef struct
{
    /** @brief Text to print once. */
    const char *text;
} PrintContext;

static double print_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    PrintContext *context = (PrintContext *)context_;
    double input = gen_eval(args[0], eval);
    if ((input > FUNC_EPSILON || input < -FUNC_EPSILON) && context->text != NULL)
    {
        fprintf(stderr, "%s\n", context->text);
        context->text = NULL;
    }
    return input;
}

static void print_cleanup(void *context_)
{
    PrintContext *context = (PrintContext *)context_;
    free_((char *)context->text);
}

/**
 * @brief Create a function that prints a string once, when input becomes
 * non-zero.
 *
 * @param text Text to print.
 * @param input Input signal to trigger printing.
 * @return Func* Print function.
 */
Func *print_create(const char *text, Func *input)
{
    size_t size = strlen(text) + 1;
    char *copy = malloc_(size);
    if (copy == NULL)
    {
        return error_null(csErrorMemoryAlloc);
    }
    memcpy(copy, text, size);
    PrintContext initial = {.text = copy};
    // Generators borrow the label and reset their own pointer after each trigger.
    Func *func = func_create(NULL, print_eval, NULL, print_cleanup, sizeof(PrintContext), &initial, FuncFlagNone, input);
    if (!func)
    {
        free_(copy);
    }
    return func;
}

#endif // CSYNTH_PRINT_H
