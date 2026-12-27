#include <fcntl.h>
#include <unistd.h>

#include "../../../src/func/gen/const.h"
#include "../../../src/func/monitor/print.h"
#include "../../util/test.h"

void test_print(void)
{
    char label[] = "beat";
    Func *note = print_create(label, const_(.25));
    label[0] = 'x';
    Gen *a = gen_create(note);
    assert_not_null(a);
    Gen *b = gen_create(note);
    assert_not_null(b);
    Gen *silent = gen_create(print_create("silent", const_(0)));
    assert_not_null(silent);

    int saved = fcntl(STDERR_FILENO, F_DUPFD_CLOEXEC, 0);
    assert(saved >= 0);
    int output[2];
    assert_long_equal(pipe(output), 0);
    assert_long_equal(dup2(output[1], STDERR_FILENO), STDERR_FILENO);
    close(output[1]);

    assert_double_equal(gen_eval(a, NULL), .25);
    assert_double_equal(gen_eval(a, NULL), .25);
    gen_reset(a);
    assert_double_equal(gen_eval(a, NULL), .25);
    assert_double_equal(gen_eval(b, NULL), .25);
    assert_double_equal(gen_eval(silent, NULL), 0);
    fflush(stderr);
    assert_long_equal(dup2(saved, STDERR_FILENO), STDERR_FILENO);
    close(saved);

    char text[64] = {0};
    assert_long_equal(read(output[0], text, sizeof(text)), 15);
    close(output[0]);
    assert_string_equal(text, "beat\nbeat\nbeat\n");

    gen_free(silent);
    gen_reset(b);
    gen_free(a);
    gen_free(b);
    func_free();
}
