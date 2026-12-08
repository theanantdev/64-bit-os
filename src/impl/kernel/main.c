#include "print.h"

void kernel_main(){
    print_clear();
    print_set_color(PRINT_COLOR_WHITE, PRINT_COLOR_BLACK);
    print_string("Welcome to our 64-bit OS!\n");    
}