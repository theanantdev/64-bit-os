#include "print.h"
#include "x86_64/rtc.h"
#include "keyboard.h"

void handle_input(struct KeyboardEvent event)
{
    char character = keyboard_event_to_ascii(event);
    if (character == '\b')
        print_backspace();
    else if (character != 0)
        print_char(character);
}

void kernel_main()
{
    print_clear();
    print_set_color(PRINT_COLOR_WHITE, PRINT_COLOR_BLACK);
    print_string("Welcome to the 64-bit OS!\n");
    print_string("Current seconds from RTC: ");
    uint8_t seconds = rtc_seconds();
    print_uint64_dec(seconds);
    print_newline();

    keyboard_set_handler(handle_input);
    keyboard_init();

    while (1)
    {
        asm volatile("hlt");
    }
}
