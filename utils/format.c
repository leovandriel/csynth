//usr/bin/gcc "$0" -o bin/format -Wall -Wextra -O3 && ./bin/format "$@"; exit $?
#include "./shared/directory.h"
#include "./shared/process.h"

static int check;

static int format_file(char *path)
{
    if (!is_c_source(path))
    {
        return 0;
    }
    int result = check ? process_run("clang-format", "--dry-run", "--Werror", "--", path)
                       : process_run("clang-format", "-i", "--", path);
    if (result || !has_suffix(path, ".c"))
    {
        return result;
    }
    struct stat st;
    if (stat(path, &st))
    {
        perror(path);
        return 1;
    }
    if (!(st.st_mode & S_IXUSR))
    {
        if (check)
        {
            fprintf(stderr, "Missing executable bit: %s\n", path);
            return 1;
        }
        if (chmod(path, st.st_mode | S_IXUSR))
        {
            perror(path);
            return 1;
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    check = argc > 1 && !strcmp(argv[1], "--check");
    if (argc > 2 + check)
    {
        fprintf(stderr, "Usage: ./utils/format.c [--check] [directory]\n");
        return 1;
    }
    return for_each_file(argc > 1 + check ? argv[1 + check] : ".", "", format_file);
}
