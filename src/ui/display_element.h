#ifndef CSYNTH_DISPLAY_ELEMENT_H
#define CSYNTH_DISPLAY_ELEMENT_H

#include "../event/control_event.h"
#include "../event/state_event.h"

/**
 * @brief A key and value to be displayed, e.g. a control value.
 */
typedef struct DisplayElement
{
    /** @brief Type of element's key. */
    StateEventKeyType key_type;
    union
    {
        /** @brief If control key, the control key. */
        ControlEventKey control_key;
        /** @brief If label key, the label string. */
        const char *label_key;
    };
    /** @brief Type of element's value. */
    StateEventValueType value_type;
    union
    {
        /** @brief If int value, the int value. */
        int int_value;
        /** @brief If size value, the size value. */
        size_t size_value;
        /** @brief If double value, the double value. */
        double double_value;
    };
    /** @brief If label, the label string. */
    const char *label;
    /** @brief Whether this element is in selected state. */
    bool selected;
    /** @brief Next element in the linked list. */
    struct DisplayElement *next;
} DisplayElement;

static inline bool display_element_matches(const DisplayElement *element, const StateEvent *event)
{
    if (element->key_type != event->key_type)
    {
        return false;
    }
    switch (event->key_type)
    {
    case StateEventKeyTypeControl:
        return control_event_key_equal(element->control_key, *(const ControlEventKey *)event->key);
    case StateEventKeyTypeLabel:
        return !strcmp(element->label, event->key);
    case StateEventKeyTypeNone:
        return false;
    }
    return false;
}

static inline bool display_element_update(DisplayElement *element, const StateEvent *event)
{
    if (!display_element_matches(element, event))
    {
        return false;
    }
    const void *value = event->value;
    switch (event->value_type)
    {
    case StateEventValueTypeNone:
        return false;
    case StateEventValueTypeSelected:
        // Selection changes the label without replacing the displayed value.
        element->selected = value && *(const bool *)value;
        return true;
    case StateEventValueTypeBool:
    case StateEventValueTypeBoolInv:
    case StateEventValueTypeTrigger:
        element->int_value = value && *(const bool *)value;
        break;
    case StateEventValueTypeInt:
        element->int_value = value ? *(const int *)value : 0;
        break;
    case StateEventValueTypeSize:
        element->size_value = value ? *(const size_t *)value : 0;
        break;
    case StateEventValueTypeDouble:
    case StateEventValueTypeScientific:
        element->double_value = value ? *(const double *)value : 0.;
        break;
    }
    element->value_type = event->value_type;
    return true;
}

#endif // CSYNTH_DISPLAY_ELEMENT_H
