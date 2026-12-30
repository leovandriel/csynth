#ifndef CSYNTH_KEY_LIST_H
#define CSYNTH_KEY_LIST_H

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../mem/alloc.h"
#include "../util/error.h"
#include "./file.h"

/**
 * @brief Key stroke event, at a specific time.
 */
typedef struct KeyboardEvent
{
    /** @brief Time in seconds. */
    double time;
    /** @brief Key code. */
    int key;
    /** @brief Next event in the linked list. */
    struct KeyboardEvent *next;
} KeyboardEvent;

/**
 * @brief List of key stroke events.
 */
typedef struct
{
    /** @brief First event in the list. */
    KeyboardEvent *head;
    /** @brief Last event in the list. */
    KeyboardEvent *tail;
} KeyList;

csError key_list_add(KeyList *list, KeyboardEvent event)
{
    KeyboardEvent *new_event = malloc_(sizeof(KeyboardEvent));
    if (new_event == NULL)
    {
        return error_type(csErrorMemoryAlloc);
    }
    *new_event = event;
    if (list->head == NULL)
    {
        list->head = new_event;
        list->tail = new_event;
    }
    else
    {
        list->tail->next = new_event;
        list->tail = new_event;
    }
    return csErrorNone;
}

void key_list_clear(KeyList *list)
{
    while (list->head)
    {
        KeyboardEvent *next = list->head->next;
        free_(list->head);
        list->head = next;
    }
    list->tail = NULL;
}

csError key_list_read_file(KeyList *list, FILE *file)
{
    KeyList pending = {0};
    char line[128];
    csError error = csErrorNone;
    while (fgets(line, sizeof(line), file))
    {
        if (!strchr(line, '\n') && !feof(file) && strlen(line) == sizeof(line) - 1)
        {
            error = csErrorFileRead;
            break;
        }
        char *start = line;
        while (isspace((unsigned char)*start))
        {
            start++;
        }
        if (!*start)
        {
            continue;
        }
        errno = 0;
        char *end;
        long key = strtol(start, &end, 10);
        if (errno || end == start || key < INT_MIN || key > INT_MAX || !isspace((unsigned char)*end))
        {
            error = csErrorFileRead;
            break;
        }
        start = end;
        long long stamp = strtoll(start, &end, 10);
        if (errno || end == start || strspn(end, " \t\r\n") != strlen(end))
        {
            error = csErrorFileRead;
            break;
        }
        error = key_list_add(&pending, (KeyboardEvent){.key = (int)key, .time = (double)stamp * 1e-3});
        if (error)
        {
            break;
        }
    }
    if (error || ferror(file))
    {
        key_list_clear(&pending);
        return error_type(error ? error : csErrorFileRead);
    }
    if (pending.head)
    {
        if (list->tail)
        {
            list->tail->next = pending.head;
        }
        else
        {
            list->head = pending.head;
        }
        list->tail = pending.tail;
    }
    return csErrorNone;
}

csError key_list_read_filename(KeyList *list, const char *filename)
{
    FILE *file = fopen_(filename, "r");
    if (file == NULL)
    {
        return error_type_message(csErrorFileOpen, "Unable to open file: %s", filename);
    }
    csError error = key_list_read_file(list, file);
    if (error != csErrorNone)
    {
        fclose_(file);
        return error;
    }
    if (fclose_(file) == EOF)
    {
        return error_type(csErrorFileClose);
    }
    return csErrorNone;
}

static inline csError keyboard_event_write(FILE *file, KeyboardEvent event)
{
    double stamp = event.time * 1e3;
    if (!isfinite(stamp) || stamp < (double)LLONG_MIN || stamp >= (double)LLONG_MAX)
    {
        return error_type(csErrorFileWrite);
    }
    int count = fprintf(file, "%d %lld\n", event.key, (long long)stamp);
    if (count < 0)
    {
        return error_type(csErrorFileWrite);
    }
    return csErrorNone;
}

csError key_list_write_file(KeyList *list, FILE *file)
{
    for (KeyboardEvent *event = list->head; event; event = event->next)
    {
        csError error = keyboard_event_write(file, *event);
        if (error)
        {
            return error;
        }
    }
    return csErrorNone;
}

csError key_list_write_filename(KeyList *list, const char *filename)
{
    FILE *file = fopen_(filename, "w");
    if (file == NULL)
    {
        return error_type_message(csErrorFileOpen, "Unable to open file: %s", filename);
    }
    csError error = key_list_write_file(list, file);
    if (error != csErrorNone)
    {
        fclose_(file);
        return error;
    }
    if (fclose_(file) == EOF)
    {
        return error_type(csErrorFileClose);
    }
    return csErrorNone;
}

#endif // CSYNTH_KEY_LIST_H
