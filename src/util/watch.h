#ifndef CSYNTH_WATCH_H
#define CSYNTH_WATCH_H

#include <errno.h>
#include <poll.h>
#include <sys/stat.h>
#include <time.h>

typedef struct
{
    const char *filename;
    struct stat last;
    int missing;
} Watch;

// The caller keeps the filename alive until watch_close.
int watch_init(Watch *watch, const char *filename)
{
    *watch = (Watch){.filename = filename};
    return stat(filename, &watch->last) == 0 ? 0 : errno;
}

static struct timespec watch_modified(const struct stat *info)
{
#ifdef __APPLE__
    return info->st_mtimespec;
#else
    return info->st_mtim;
#endif
}

// Check the path each time. Editors can replace the file or briefly remove it.
// Return 1 for a save, 0 while unchanged or absent, and -1 on error.
int watch_poll(Watch *watch)
{
    struct stat current;
    if (stat(watch->filename, &current))
    {
        if (errno != ENOENT)
        {
            return -1;
        }
        watch->missing = 1;
        return 0;
    }
    struct timespec before = watch_modified(&watch->last);
    struct timespec after = watch_modified(&current);
    int changed = watch->missing || current.st_dev != watch->last.st_dev ||
                  current.st_ino != watch->last.st_ino || current.st_size != watch->last.st_size ||
                  before.tv_sec != after.tv_sec || before.tv_nsec != after.tv_nsec;
    watch->last = current;
    watch->missing = 0;
    return changed;
}

int watch_change(Watch *watch)
{
    int changed;
    while ((changed = watch_poll(watch)) == 0)
    {
        if (poll(NULL, 0, 50) < 0)
        {
            return errno;
        }
    }
    return changed < 0 ? errno : 0;
}

void watch_close(Watch *watch)
{
    *watch = (Watch){0};
}

#endif // CSYNTH_WATCH_H
