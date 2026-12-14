//usr/bin/gcc "$0" -o bin/convert_pattern -Wall -Wextra -O3 -lm && ./bin/convert_pattern "$@"; exit $?
#include <errno.h>
#include <limits.h>
#include <math.h>

#include "../../src/core/func.h"
#include "../../src/core/gen.h"
#include "../../src/event/control_event.h"
#include "../../src/func/control/controls.h"
#include "../../src/mem/key_list.h"

void write_list(KeyList list, double step, int key, FILE *file)
{
    KeyboardEvent *current = list.head;
    double start = current->time;
    size_t offset = (size_t)(start / step);
    for (size_t i = offset; current; i++)
    {
        int chr = ' ';
        while (current)
        {
            size_t event_index = lround(current->time / step);
            if (event_index > i)
            {
                break;
            }
            if (current->key == key)
            {
                chr = '.';
            }
            current = current->next;
        }
        fputc(chr, file);
    }
}

int main(int argc, char **argv)
{
    if (argc < 3 || !argv[1][0])
    {
        fprintf(stderr, "Usage: %s keys step [filename]\n", argv[0]);
        return 1;
    }
    const char *keys = argv[1];
    char *end;
    errno = 0;
    double step = strtod(argv[2], &end);
    if (errno || *end || !isfinite(step) || step <= 0)
    {
        return error_type_message(csErrorSome, "invalid step size: %s", argv[2]);
    }

    FILE *file = NULL;
    if (argc >= 4 && strcmp(argv[3], "-") == 0)
    {
        file = stdin;
    }
    else
    {
        const char *filename = argc >= 4 ? argv[3] : DEFAULT_REC_FILENAME;
        file = fopen_(filename, "r");
        if (file == NULL)
        {
            return error_type_message(csErrorFileOpen, "Unable to open file: %s", filename);
        }
    }
    KeyList list = {0};
    csError error = key_list_read_file(&list, file);
    fclose_(file);
    if (error != csErrorNone)
    {
        return error;
    }
    if (list.head == NULL)
    {
        return error_type_message(csErrorSome, "no events found");
    }
    for (KeyboardEvent *event = list.head; event; event = event->next)
    {
        if (event->time < 0 || event->time / step >= (double)LONG_MAX)
        {
            key_list_clear(&list);
            return error_type_message(csErrorInvalidArgument, "Event outside pattern range");
        }
    }

    printf("    func patterns = add(\n");
    for (size_t i = 0; keys[i]; i++)
    {
        if (i > 0)
        {
            printf(",\n");
        }
        printf("        pattern_(\"");
        write_list(list, step, keys[i], stdout);
        printf("\", %.15g, .001, actuate(", step);
        if (keys[i] >= ' ' && keys[i] <= '~' && keys[i] != '\\' && keys[i] != '\'')
        {
            printf("'%c'", keys[i]);
        }
        else
        {
            printf("%d", keys[i]);
        }
        printf("))");
    }
    printf(");\n");

    key_list_clear(&list);
    return 0;
}