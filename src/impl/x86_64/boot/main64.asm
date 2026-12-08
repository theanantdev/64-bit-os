global long_mode_start
extern kernel_main

section .text
bits 64
long_mode_start:
    mov ax, 0 
    mov ss, ax ; set stack segment to 0
    mov ds, ax ; set data segment to 0
    mov es, ax ; set extra segment to 0
    mov fs, ax ; set fs segment to 0
    mov gs, ax ; set gs segment to 0
      ; print 'OK' to the screen
    ; mov dword [0xb8000], 0x2f4b2f4f ; 'OK' in ASCII with white on black
    call kernel_main
    hlt