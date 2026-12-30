#include "../../utils/lint/conventions.h"
#include "./test.h"

void test_conventions(void)
{
    assert_long_equal(conventions_init(), 0);
    Conventions run = conventions_for("./src/run/terminal_run.h");
    assert(matches_guard("#ifndef CSYNTH_TERMINAL_RUN_H\n", run.guard));
    assert(valid_binary("./utils/check.c", "//usr/bin/gcc \"$0\" -o bin/check -Wall"));

    assert_null(line_issue(&run, "static void *terminal_run_init(void *context)"));
    assert_null(line_issue(&run, "static inline RunLoop computer(Keys *keys)"));
    assert_null(line_issue(&run, "static inline RunLoop computer_record(Keys *keys, const char *filename)"));
    // Only the declared name counts.
    assert_not_null(line_issue(&run, "void unrelated(int terminal_run_id)"));
    assert_not_null(line_issue(&run, "int unrelated(void) { return terminal_run_init(); }"));
    assert_not_null(line_issue(&run, "int unrelated; // terminal_run"));
    assert_not_null(line_issue(&run, "static int unrelated = terminal_run_default;"));

    Conventions keys = conventions_for("./src/func/control/keys.h");
    assert_null(line_issue(&keys, "Func *tap(Keys *keys, unsigned key, Func *input)"));
    assert_null(line_issue(&keys, "static const char KEYBOARD_KEYS[] = \"abc\";"));
    conventions_free();
}
