#ifndef CSYNTH_SHARED_DIRECTORY_H
#define CSYNTH_SHARED_DIRECTORY_H

#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <regex.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static inline const char *file_name(const char *path)
{
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

static inline int has_suffix(const char *path, const char *suffix)
{
    size_t n = strlen(path), m = strlen(suffix);
    return n >= m && strcmp(path + n - m, suffix) == 0;
}

static inline int is_c_source(const char *path)
{
    return has_suffix(path, ".c") || has_suffix(path, ".h");
}

// Walk regular files, skipping hidden entries and symlinks. Stop at the first error.
static int walk_files(const char *directory, const char *suffix, const regex_t *pattern, int (*visit)(char *path))
{
    DIR *dir = opendir(directory);
    if (!dir)
    {
        perror(directory);
        return 1;
    }

    int result = 0;
    while (!result)
    {
        errno = 0;
        struct dirent *entry = readdir(dir);
        if (!entry)
        {
            if (errno)
            {
                perror(directory);
                result = 1;
            }
            break;
        }
        if (entry->d_name[0] == '.')
        {
            continue;
        }
        char path[PATH_MAX];
        if (snprintf(path, sizeof(path), "%s/%s", directory, entry->d_name) >= (int)sizeof(path))
        {
            fprintf(stderr, "Path too long under %s\n", directory);
            result = 1;
            break;
        }
        struct stat st;
        if (lstat(path, &st))
        {
            perror(path);
            result = 1;
            break;
        }
        if (S_ISDIR(st.st_mode))
        {
            result = walk_files(path, suffix, pattern, visit);
        }
        else if (S_ISREG(st.st_mode) && has_suffix(path, suffix) && (!pattern || !regexec(pattern, path, 0, NULL, 0)))
        {
            result = visit(path);
        }
    }
    closedir(dir);
    return result;
}

static inline int for_each_file(const char *directory, const char *suffix, int (*visit)(char *))
{
    return walk_files(directory, suffix, NULL, visit);
}

static inline int for_each_match(const char *directory, const char *suffix, const char *filter, int (*visit)(char *))
{
    if (!filter || !*filter)
    {
        return for_each_file(directory, suffix, visit);
    }
    regex_t pattern;
    int error = regcomp(&pattern, filter, REG_NOSUB);
    if (error)
    {
        char message[256];
        regerror(error, &pattern, message, sizeof(message));
        fprintf(stderr, "Invalid pattern '%s': %s\n", filter, message);
        return 1;
    }
    int result = walk_files(directory, suffix, &pattern, visit);
    regfree(&pattern);
    return result;
}

#endif // CSYNTH_SHARED_DIRECTORY_H
