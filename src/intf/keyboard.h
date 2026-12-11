#pragma once

#include <stdint.h>

enum
{
    KEYBOARD_EVENT_TYPE_MAKE = 0,
    KEYBOARD_EVENT_TYPE_BREAK = 1
};
struct KeyboardEvent
{
    uint8_t type; // 0 for make, 1 for break
    uint16_t scancode;
};

void keyboard_init();
void keyboard_set_handler(void (*handler)(struct KeyboardEvent));
char keyboard_event_to_ascii(struct KeyboardEvent event);
