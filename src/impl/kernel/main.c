#include "print.h"
#include "x86_64/rtc.h"
#include "keyboard.h"

#define KEY_CODE_A 0x1E
#define KEY_CODE_B 0x30
#define KEY_CODE_C 0x2E
#define KEY_CODE_D 0x20
#define KEY_CODE_E 0x12
#define KEY_CODE_F 0x21
#define KEY_CODE_G 0x22
#define KEY_CODE_H 0x23
#define KEY_CODE_I 0x17
#define KEY_CODE_J 0x24
#define KEY_CODE_K 0x25
#define KEY_CODE_L 0x26
#define KEY_CODE_M 0x32
#define KEY_CODE_N 0x31
#define KEY_CODE_O 0x18
#define KEY_CODE_P 0x19
#define KEY_CODE_Q 0x10
#define KEY_CODE_R 0x13
#define KEY_CODE_S 0x1F
#define KEY_CODE_T 0x14
#define KEY_CODE_U 0x16
#define KEY_CODE_V 0x2F
#define KEY_CODE_W 0x11
#define KEY_CODE_X 0x2D
#define KEY_CODE_Y 0x15
#define KEY_CODE_Z 0x2C
#define KEY_CODE_1 0x02
#define KEY_CODE_2 0x03
#define KEY_CODE_3 0x04
#define KEY_CODE_4 0x05
#define KEY_CODE_5 0x06
#define KEY_CODE_6 0x07
#define KEY_CODE_7 0x08
#define KEY_CODE_8 0x09
#define KEY_CODE_9 0x0A
#define KEY_CODE_0 0x0B

#define KEY_CODE_ENTER 0x1C
#define KEY_CODE_BACKSPACE 0x0E
#define KEY_CODE_SPACE 0x39

char to_ascii(uint16_t code)
{
    switch (code)
    {
    case KEY_CODE_A:
        return 'a';
    case KEY_CODE_B:
        return 'b';
    case KEY_CODE_C:
        return 'c';
    case KEY_CODE_D:
        return 'd';
    case KEY_CODE_E:
        return 'e';
    case KEY_CODE_F:
        return 'f';
    case KEY_CODE_G:
        return 'g';
    case KEY_CODE_H:
        return 'h';
    case KEY_CODE_I:
        return 'i';
    case KEY_CODE_J:
        return 'j';
    case KEY_CODE_K:
        return 'k';
    case KEY_CODE_L:
        return 'l';
    case KEY_CODE_M:
        return 'm';
    case KEY_CODE_N:
        return 'n';
    case KEY_CODE_O:
        return 'o';
    case KEY_CODE_P:
        return 'p';
    case KEY_CODE_Q:
        return 'q';
    case KEY_CODE_R:
        return 'r';
    case KEY_CODE_S:
        return 's';
    case KEY_CODE_T:
        return 't';
    case KEY_CODE_U:
        return 'u';
    case KEY_CODE_V:
        return 'v';
    case KEY_CODE_W:
        return 'w';
    case KEY_CODE_X:
        return 'x';
    case KEY_CODE_Y:
        return 'y';
    case KEY_CODE_Z:
        return 'z';

    case KEY_CODE_1:
        return '1';
    case KEY_CODE_2:
        return '2';
    case KEY_CODE_3:
        return '3';
    case KEY_CODE_4:
        return '4';
    case KEY_CODE_5:
        return '5';
    case KEY_CODE_6:
        return '6';
    case KEY_CODE_7:
        return '7';
    case KEY_CODE_8:
        return '8';
    case KEY_CODE_9:
        return '9';
    case KEY_CODE_0:
        return '0';

    case KEY_CODE_ENTER:
        return '\n';
    case KEY_CODE_BACKSPACE:
        return '\b';
    case KEY_CODE_SPACE:
        return ' ';
    default:
        return '?';
    }
}

void handle_input(struct KeyboardEvent event)
{
    if (event.type == KEYBOARD_EVENT_TYPE_MAKE)
    {
        print_set_color(PRINT_COLOR_LIGHT_GREEN, PRINT_COLOR_BLACK);
        char ascii = to_ascii(event.scancode);
        if (ascii != 0)
        {
            print_char(ascii);
        }
    }
    else if (event.type == KEYBOARD_EVENT_TYPE_BREAK)
    {
        // Handle key release if needed
    }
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

    keyboard_init();
    keyboard_set_handler(handle_input);

    while (1)
    {
        // Main loop
    }
}