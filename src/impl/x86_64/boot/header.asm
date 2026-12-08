section .multiboot_header
align 8
header_start:
    ; Magic number for the bootloader header
    dd 0xe85250d6 ; multiboot header magic number
    ; architecture
    dd 0x00000000 ; architecture (0 for i386)
    ; header length
    dd header_end - header_start
    ; checksum
    dd 0x100000000 -(0xe85250d6 + 0 + (header_end - header_start))
    ; end tag
    dw 0x0000 ; end tag
    dw 0x0000 ; end tag
    dd 0x00000000 ; end tag
header_end: