#ifndef CSYNTH_DISPLAY_RENDER_H
#define CSYNTH_DISPLAY_RENDER_H

#include <stdio.h>

#include "./display_element.h"

static void display_render_label(FILE *out, const DisplayElement *element)
{
    if (element->label || element->key_type == StateEventKeyTypeLabel)
    {
        fprintf(out, element->selected ? "{%s}" : " %s ", element->label ? element->label : "?");
        return;
    }
    if (element->key_type != StateEventKeyTypeControl)
    {
        return;
    }
    const ControlEventKey *key = &element->control_key;
    switch (key->type)
    {
    case ControlEventTypeNone:
    case ControlEventTypeAllNotesOff:
        break;
    case ControlEventTypeKeyboard:
        fprintf(out, element->selected ? "{%c}" : " %c ", key->keyboard);
        break;
    case ControlEventTypeMidi:
        fprintf(out, element->selected ? "{%d:%d}" : " %d:%d ", key->midi.channel, key->midi.data1);
        break;
    }
}

static void display_render_element(FILE *out, const DisplayElement *element)
{
    display_render_label(out, element);
    switch (element->value_type)
    {
    case StateEventValueTypeNone:
    case StateEventValueTypeSelected:
        break;
    case StateEventValueTypeBool:
        fprintf(out, "[%s] ", element->int_value ? "x" : " ");
        break;
    case StateEventValueTypeBoolInv:
        fprintf(out, "[%s] ", element->int_value ? " " : "x");
        break;
    case StateEventValueTypeTrigger:
        fprintf(out, "[%s] ", element->int_value ? "!" : "?");
        break;
    case StateEventValueTypeInt:
        fprintf(out, "[%d] ", element->int_value);
        break;
    case StateEventValueTypeSize:
        fprintf(out, "[%zu] ", element->size_value);
        break;
    case StateEventValueTypeDouble:
        fprintf(out, "[%.2f] ", element->double_value);
        break;
    case StateEventValueTypeScientific:
        fprintf(out, "[%.2e] ", element->double_value);
        break;
    }
}

static void display_render_clear(FILE *out)
{
    fprintf(out, "\r\e[K");
}

static void display_render_list(FILE *out, const DisplayElement *list)
{
    if (list != NULL)
    {
        display_render_clear(out);
    }
    for (const DisplayElement *element = list; element != NULL; element = element->next)
    {
        display_render_element(out, element);
    }
}

#endif // CSYNTH_DISPLAY_RENDER_H
