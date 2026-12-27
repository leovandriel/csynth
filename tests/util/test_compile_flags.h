#include "../../utils/shared/flags.h"
#include "./test.h"

void test_compile_flags(void)
{
    char line[] = "//usr/bin/gcc \"$0\" -o bin/beep -Wall -Wextra -O3 -lm -lportaudio -DTRACE && ./bin/beep -lignored";
    char *extra[] = {"-lm", "-O0", "-Ipath with spaces", NULL};
    char *flags[7];
    assert_long_equal(compile_flags(line, extra, flags, 7), 0);
    assert(!strcmp(flags[0], "-O3"));
    assert(!strcmp(flags[1], "-lportaudio"));
    assert(!strcmp(flags[2], "-DTRACE"));
    assert(!strcmp(flags[3], "-lm"));
    assert(!strcmp(flags[4], "-O0"));
    assert(!strcmp(flags[5], "-Ipath with spaces"));
    assert_null(flags[6]);

    char plain[] = "// a comment about -lm && -lportaudio";
    assert_long_equal(compile_flags(plain, extra, flags, 7), 0);
    assert(!strcmp(flags[0], "-lm"));
    assert_null(flags[3]);
    assert_long_equal(compile_flags(plain, extra, flags, 3), -1);
}
