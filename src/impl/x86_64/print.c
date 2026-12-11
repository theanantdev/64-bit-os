#include "print.h"
const static size_t NUM_COLS = 80;
const static size_t NUM_ROWS = 25;
struct Char
{
    char character;
    uint8_t color;
};

struct Char *buffer = (struct Char *)0xB8000;
size_t col = 0;
size_t row = 0;
uint8_t color = PRINT_COLOR_WHITE | (PRINT_COLOR_BLACK << 4);

void clear_row(size_t row)
{
    struct Char empty = (struct Char){
        character : ' ',
        color : color
    };
    for (size_t i = 0; i < NUM_COLS; i++)
    {
        buffer[row * NUM_COLS + i] = empty;
    }
}

void print_clear()
{
    for (size_t i = 0; i < NUM_ROWS; i++)
    {
        clear_row(i);
    }
    col = 0;
    row = 0;
}

void print_newline()
{
    col = 0;
    if (row < NUM_ROWS - 1)
    {
        row++;
        return;
    }
    // If we're at the bottom of the screen, scroll the buffer
    for (size_t i = 1; i < NUM_ROWS; i++)
    {
        for (size_t j = 0; j < NUM_COLS; j++)
        {
            struct Char current = buffer[i * NUM_COLS + j];
            buffer[col + NUM_COLS * (i - 1) + j] = current;
        }
    }
    clear_row(NUM_ROWS - 1);
    row = NUM_ROWS - 1;
}

void print_char(char character)
{
    if (character == '\n')
    {
        print_newline();
        return;
    }
    if (col >= NUM_COLS)
    {
        print_newline();
    }
    buffer[row * NUM_COLS + col] = (struct Char){
        character : (uint8_t)character,
        color : color,
    };
    col++;
}

void print_backspace()
{
    if (col == 0)
    {
        if (row == 0)
            return;
        row--;
        col = NUM_COLS;
    }
    col--;
    buffer[row * NUM_COLS + col] = (struct Char){' ', color};
}

void print_string(char *str)
{
    for (size_t i = 0; 1; i++)
    {
        char character = (uint8_t)str[i];
        if (character == '\0')
        {
            return;
        }
        print_char(character);
    }
}

void print_set_color(uint8_t foreground, uint8_t background)
{
    color = foreground + (background << 4);
}

void print_uint64_dec(uint64_t value)
{
    if (value == 0)
    {
        print_char('0');
        return;
    }
    char buffer[20];
    int i = 0;
    while (value > 0)
    {
        buffer[i++] = '0' + (value % 10);
        value /= 10;
    }
    while (i-- > 0)
    {
        print_char(buffer[i]);
    }
}

void print_uint64_hex(uint64_t value)
{
    if (value == 0)
    {
        print_string("0x0");
        return;
    }
    char buffer[16];
    int i = 0;
    while (value > 0)
    {
        uint8_t digit = value & 0xF;
        if (digit < 10)
        {
            buffer[i++] = '0' + digit;
        }
        else
        {
            buffer[i++] = 'A' + (digit - 10);
        }
        value >>= 4;
    }
    while (i-- > 0)
    {
        print_char(buffer[i]);
    }
}

void print_uint64_bin(uint64_t value)
{
    if (value == 0)
    {
        print_string("0b0");
        return;
    }
    char buffer[64];
    int i = 0;
    while (value > 0)
    {
        buffer[i++] = '0' + (value & 1);
        value >>= 1;
    }
    while (i-- > 0)
    {
        print_char(buffer[i]);
    }
}
