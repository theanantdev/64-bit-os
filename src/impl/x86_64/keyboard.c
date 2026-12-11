#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "x86_64/idt.h"
#include "keyboard.h"
#include "x86_64/ps2.h"

#define KEYBOARD_EXTENDED_SCAN_CODE 0xE0
#define SCANCODE_CAPS_LOCK 0x3A
#define SCANCODE_LEFT_SHIFT 0x2A
#define SCANCODE_RIGHT_SHIFT 0x36

static void (*keyboard_handler_user)(struct KeyboardEvent event);

/* Set-1 scan codes, indexed by the low seven bits of a make code. */
static const char keymap[2][128] = {
    [0] = {
        [0x02]='1',[0x03]='2',[0x04]='3',[0x05]='4',[0x06]='5',
        [0x07]='6',[0x08]='7',[0x09]='8',[0x0A]='9',[0x0B]='0',
        [0x0C]='-',[0x0D]='=',[0x0E]='\b',[0x0F]='\t',
        [0x10]='q',[0x11]='w',[0x12]='e',[0x13]='r',[0x14]='t',
        [0x15]='y',[0x16]='u',[0x17]='i',[0x18]='o',[0x19]='p',
        [0x1A]='[',[0x1B]=']',[0x1C]='\n',[0x1E]='a',[0x1F]='s',
        [0x20]='d',[0x21]='f',[0x22]='g',[0x23]='h',[0x24]='j',
        [0x25]='k',[0x26]='l',[0x27]=';',[0x28]='\'',[0x29]='`',
        [0x2B]='\\',[0x2C]='z',[0x2D]='x',[0x2E]='c',[0x2F]='v',
        [0x30]='b',[0x31]='n',[0x32]='m',[0x33]=',',[0x34]='.',
        [0x35]='/',[0x39]=' '
    },
    [1] = {
        [0x02]='!',[0x03]='@',[0x04]='#',[0x05]='$',[0x06]='%',
        [0x07]='^',[0x08]='&',[0x09]='*',[0x0A]='(',[0x0B]=')',
        [0x0C]='_',[0x0D]='+',[0x10]='Q',[0x11]='W',[0x12]='E',
        [0x13]='R',[0x14]='T',[0x15]='Y',[0x16]='U',[0x17]='I',
        [0x18]='O',[0x19]='P',[0x1A]='{',[0x1B]='}',[0x1E]='A',
        [0x1F]='S',[0x20]='D',[0x21]='F',[0x22]='G',[0x23]='H',
        [0x24]='J',[0x25]='K',[0x26]='L',[0x27]=':',[0x28]='"',
        [0x29]='~',[0x2B]='|',[0x2C]='Z',[0x2D]='X',[0x2E]='C',
        [0x2F]='V',[0x30]='B',[0x31]='N',[0x32]='M',[0x33]='<',
        [0x34]='>',[0x35]='?'
    }
};

static bool shift_down;
static bool caps_lock;

static void keyboard_irq_handler(void)
{
    static bool extended;
    uint8_t scan_code = ps2_read_scan_code();
    if (scan_code == KEYBOARD_EXTENDED_SCAN_CODE) {
        extended = true;
        return;
    }

    bool released = (scan_code & 0x80) != 0;
    uint8_t code = scan_code & 0x7F;
    if (!extended && (code == SCANCODE_LEFT_SHIFT || code == SCANCODE_RIGHT_SHIFT)) {
        shift_down = !released;
    }
    if (!extended && code == SCANCODE_CAPS_LOCK && !released)
        caps_lock = !caps_lock;

    struct KeyboardEvent event = {
        .type = released ? KEYBOARD_EVENT_TYPE_BREAK : KEYBOARD_EVENT_TYPE_MAKE,
        .scancode = (uint16_t)code | (extended ? 0xE000 : 0)
    };
    extended = false;
    if (keyboard_handler_user != NULL)
        keyboard_handler_user(event);
}

void keyboard_init(void)
{
    idt_init();
    idt_set_handler_keyboard(keyboard_irq_handler);
}

void keyboard_set_handler(void (*handler)(struct KeyboardEvent))
{
    keyboard_handler_user = handler;
}

char keyboard_event_to_ascii(struct KeyboardEvent event)
{
    if (event.type != KEYBOARD_EVENT_TYPE_MAKE || (event.scancode & 0xFF00))
        return 0;
    uint8_t code = (uint8_t)event.scancode;
    if (code >= 128)
        return 0;
    char value = keymap[shift_down ? 1 : 0][code];
    if (caps_lock && value >= 'a' && value <= 'z')
        value = (char)(value - 'a' + 'A');
    else if (caps_lock && shift_down && value >= 'A' && value <= 'Z')
        value = (char)(value - 'A' + 'a');
    return value;
}
