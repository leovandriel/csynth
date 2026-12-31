#ifndef CSYNTH_LINT_CONVENTIONS_H
#define CSYNTH_LINT_CONVENTIONS_H

#include <ctype.h>
#include <strings.h>

#include "../shared/directory.h"

static regex_t allocation, file_io;

static int conventions_init(void)
{
    int flags = REG_EXTENDED | REG_NOSUB;
    if (regcomp(&allocation, "(^|[^[:alnum:]_.>])(malloc|calloc|realloc|free)[[:space:]]*[(]", flags))
    {
        return 1;
    }
    if (regcomp(&file_io, "(^|[^[:alnum:]_])(fopen|fclose)[[:space:]]*[(]", flags))
    {
        regfree(&allocation);
        return 1;
    }
    return 0;
}

static void conventions_free(void)
{
    regfree(&allocation);
    regfree(&file_io);
}

// Implementation names follow the header. Collections of musical shorthands
// use the names a composer would write, such as tap and toggle in keys.h.
static int requires_prefix(const char *path, const char *name)
{
    const char *exceptions[] = {"notes", "envelopes", "time", "biquad", "times", "func_tools", "percussion", "keys"};
    for (size_t i = 0; i < sizeof(exceptions) / sizeof(*exceptions); i++)
    {
        if (!strcmp(name, exceptions[i]))
        {
            return 0;
        }
    }
    // For example, src/func/filter/filters.h.
    char parent[PATH_MAX], plural[NAME_MAX + 2];
    snprintf(parent, sizeof(parent), "%.*s", (int)(file_name(path) - path) - 1, path);
    snprintf(plural, sizeof(plural), "%ss", file_name(parent));
    return strcmp(name, plural) != 0;
}

static int valid_declaration(const char *line, const char *name)
{
    if (!line[0] || isspace((unsigned char)line[0]) || strchr("{}#/", line[0]) || !strncmp(line, "typedef ", 8))
    {
        return 1;
    }
    // For a top-level function or variable, the identifier ends before
    // the parameter list, array bound, initializer or semicolon.
    const char *end = strpbrk(line, "([=;");
    if (!end)
    {
        return 1;
    }
    while (end > line && isspace((unsigned char)end[-1]))
    {
        end--;
    }
    const char *word = end;
    while (word > line && (isalnum((unsigned char)word[-1]) || word[-1] == '_'))
    {
        word--;
    }
    if (!strncasecmp(word, name, strlen(name)))
    {
        return 1;
    }

    // Mixed headers also expose these shorter names alongside their implementation.
    static const struct
    {
        const char *header, *prefix;
    } aliases[] = {
        {"const", "_"},
        {"gamma", "map_"},
        {"ppm_header", "ppm_"},
        {"room", "in_room"},
        {"scale", "pitch_shift"},
        {"sort", "g_sort_"},
        {"terminal_run", "computer"},
        {"viz", "piano_keys"},
        {"viz", "button"},
        {"viz", "slider"},
        {"viz", "dial"},
        {"viz", "bend_wheel"},
        {"viz", "keybed"},
        {"writer", "write_"},
    };
    for (size_t i = 0; i < sizeof(aliases) / sizeof(*aliases); i++)
    {
        if (!strcmp(name, aliases[i].header) && !strncmp(word, aliases[i].prefix, strlen(aliases[i].prefix)))
        {
            return 1;
        }
    }
    return 0;
}

// A utility's directory is part of its executable name. For instance,
// utils/inspect/wav.c builds bin/inspect_wav and demo/func/gen/wav.c builds bin/wav.
static int valid_binary(const char *path, const char *line)
{
    if (!has_suffix(path, ".c"))
    {
        return 1;
    }
    const char *name = file_name(path);
    if (!strncmp(path, "./utils/", strlen("./utils/")))
    {
        name = path + strlen("./utils/");
    }
    // Live instruments and sketches can use demo_ to avoid name collisions.
    int allow_prefix = !strncmp(path, "./demo/live/", strlen("./demo/live/")) ||
                       !strncmp(path, "./demo/sketches/", strlen("./demo/sketches/"));
    const char *prefix = allow_prefix && strstr(line, "-o bin/demo_") ? "demo_" : "";
    char output[PATH_MAX + 16];
    snprintf(output, sizeof(output), "bin/%s%.*s ", prefix, (int)strlen(name) - 2, name);
    for (char *p = output + 4; *p; p++)
    {
        if (*p == '/')
        {
            *p = '_';
        }
    }
    return strstr(line, output) != NULL;
}

typedef struct
{
    char name[NAME_MAX + 1];
    char guard[NAME_MAX + 32];
    int prefix;
    int check_files;
    int check_allocs;
} Conventions;

static Conventions conventions_for(const char *path)
{
    Conventions rules = {0};
    rules.check_files = strcmp(path, "./src/io/file.h") != 0;
    rules.check_allocs = rules.check_files && strcmp(path, "./src/mem/alloc.h") != 0;
    if (!strncmp(path, "./src/", 6) && has_suffix(path, ".h"))
    {
        const char *base = file_name(path);
        snprintf(rules.name, sizeof(rules.name), "%.*s", (int)strlen(base) - 2, base);
        rules.prefix = requires_prefix(path, rules.name);
        snprintf(rules.guard, sizeof(rules.guard), "CSYNTH_%s_H", rules.name);
        for (char *p = rules.guard; *p; p++)
        {
            *p = (char)toupper((unsigned char)*p);
        }
    }
    return rules;
}

static int matches_guard(const char *line, const char *guard)
{
    size_t len = strlen(guard);
    return !strncmp(line, "#ifndef ", 8) && !strncmp(line + 8, guard, len) && isspace((unsigned char)line[8 + len]);
}

static const char *line_issue(const Conventions *rules, const char *line)
{
    if (rules->check_allocs && !regexec(&allocation, line, 0, NULL, 0))
    {
        return "Use malloc_, calloc_, realloc_ or free_";
    }
    if (rules->check_files && !regexec(&file_io, line, 0, NULL, 0))
    {
        return "Use fopen_ or fclose_";
    }
    if (rules->prefix && !valid_declaration(line, rules->name))
    {
        return "Invalid declaration";
    }
    return NULL;
}

#endif // CSYNTH_LINT_CONVENTIONS_H
