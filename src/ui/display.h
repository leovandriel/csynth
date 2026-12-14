#ifndef CSYNTH_DISPLAY_H
#define CSYNTH_DISPLAY_H

#include "./display_element.h"
#include "./display_render.h"

/**
 * @brief Collection of global display state.
 */
typedef struct
{
    /** @brief Linked list of display elements. */
    DisplayElement *element_list;
    /** @brief Event context for display events. */
    StateEventContext event_context;
    /** @brief Whether an event has changed the display since the last render. */
    bool needs_render;
} DisplayGlobal;

static DisplayGlobal display_global = {0};

void display_free(void)
{
    while (display_global.element_list != NULL)
    {
        DisplayElement *next = display_global.element_list->next;
        free_(display_global.element_list);
        display_global.element_list = next;
    }
}

void display_render(void)
{
    if (display_global.needs_render)
    {
        display_render_list(stdout, display_global.element_list);
        display_global.needs_render = false;
    }
}

static void display_handle_event(StateEvent *event, __U void *context)
{
    for (DisplayElement *element = display_global.element_list; element; element = element->next)
    {
        if (display_element_update(element, event))
        {
            display_global.needs_render = true;
        }
    }
}

csError display_show(void)
{
    if (display_global.event_context.handle_event != NULL)
    {
        return error_type_message(csErrorInit, "Display already shown");
    }
    display_global.event_context.handle_event = display_handle_event;
    csError error = state_event_add(&display_global.event_context);
    if (error != csErrorNone)
    {
        return error;
    }
    display_render_list(stdout, display_global.element_list);
    return csErrorNone;
}

csError display_hide(void)
{
    if (display_global.event_context.handle_event == NULL)
    {
        return error_type_message(csErrorInit, "Display not shown");
    }
    csError error = state_event_remove(&display_global.event_context);
    if (error != csErrorNone)
    {
        return error;
    }
    display_global.event_context.handle_event = NULL;
    display_render_clear(stdout);
    return csErrorNone;
}

static csError display_element(DisplayElement element_)
{
    DisplayElement *element = malloc_(sizeof(DisplayElement));
    if (element == NULL)
    {
        return error_type(csErrorMemoryAlloc);
    }
    *element = element_;
    element->next = display_global.element_list;
    display_global.element_list = element;
    return csErrorNone;
}

csError display_keyboard(int key, const char *label)
{
    DisplayElement element = {
        .key_type = StateEventKeyTypeControl,
        .control_key = {
            .type = ControlEventTypeKeyboard,
            .keyboard = key,
        },
        .label = label,
    };
    return display_element(element);
}

csError display_keyboard_(int key) { return display_keyboard(key, NULL); }

csError display_midi(size_t channel, size_t control, const char *label)
{
    DisplayElement element = {
        .key_type = StateEventKeyTypeControl,
        .control_key = {
            .type = ControlEventTypeMidi,
            .midi = {
                .type = MidiTypeController,
                .channel = channel - 1,
                .data1 = control,
            },
        },
        .label = label,
    };
    return display_element(element);
}

csError display_midi_(size_t channel, size_t control) { return display_midi(channel, control, NULL); }

csError display_label(const char *label)
{
    return display_element((DisplayElement){
        .key_type = StateEventKeyTypeLabel,
        .label = label,
    });
}

#endif // CSYNTH_DISPLAY_H
