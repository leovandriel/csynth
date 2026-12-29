//usr/bin/gcc "$0" -o bin/field -Wall -Wextra -O3 -lm && ./bin/field "$@"; exit $?
#include "../../../src/func/all.h"

int main(void)
{
    double level = .25;
    Gen *gain = gen_create(mul_(2, field(&level)));
    printf("%g\n", gen_eval(gain, NULL));
    level = .5;
    printf("%g\n", gen_eval(gain, NULL));
    gen_free(gain);
    func_free();
}
