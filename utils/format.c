//usr/bin/gcc "$0" -o bin/format -Wall -Wextra -O3 && ./bin/format "$@"; exit $?
#include "./shared/directory.h"
#include "./shared/process.h"

static int format_file(char *path)
{
    int executable = has_suffix(path, ".c");
    if (!executable && !has_suffix(path, ".h"))
    {
        return 0;
    }
    int status = process_run("clang-format", "-i", "--", path);
    if (status || !executable)
    {
        return status;
    }
    struct stat st;
    if (stat(path, &st) || (!(st.st_mode & S_IXUSR) && chmod(path, st.st_mode | S_IXUSR)))
    {
        perror(path);
        return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    return for_each_file(argc > 1 ? argv[1] : ".", "", format_file);
}
