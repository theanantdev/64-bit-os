global start
extern long_mode_start

section .text
bits 32
start:
    mov esp, stack_top


    call check_multiboot
    call check_cpuid
    call check_long_mode

    call setup_page_tables
    call enable_paging

    lgdt [gdt64.pointer] ; load GDT Pointer
    jmp gdt64.code_segment:long_mode_start ; jmp to long mode start


   
    hlt

check_multiboot:
    cmp eax, 0x36d76289 ; check if the magic number is correct
    jne .no_multiboot
    ret
.no_multiboot:
    mov al, "M"
    jmp error

check_cpuid:
    pushfd
    pop eax 
    mov ecx, eax
    xor eax, 1<<21
    push eax
    popfd
    pushfd
    pop eax
    push ecx
    popfd
    cmp eax, ecx
    je .no_cpuid
    ret
.no_cpuid:
    mov al, "C"
    jmp error

check_long_mode:
    mov eax, 0x80000000
    cpuid
    cmp eax, 0x80000001
    jb .no_long_mode
    mov eax, 0x80000001
    cpuid
    test edx, 1<<29 ; check if the long mode bit is set
    jz .no_long_mode
    ret
.no_long_mode:
    mov al, "L"
    jmp error

setup_page_tables:
    mov eax, page_table_l3
    or eax, 0b11 ; present and writable
    mov [page_table_l4], eax ; set L4 entry to point to L3

    mov eax, page_table_l2
    or eax, 0b11 ; present and writable
    mov [page_table_l3], eax ; set L3 entry to point to L2

    mov ecx, 0 ; Counter
.loop:

    mov eax, 0x20000; ; 2MB page size
    mul ecx
    or eax, 0b10000011 ; present, writable, and 2MB page
    mov [page_table_l2 + ecx*8], eax ; set L2 entry


    inc ecx ; increment counter
    cmp ecx, 512 ; check if we have filled all 512 entries
    jne .loop ; if not, continue the loop

    ret

enable_paging:
    ; pass page table location to cpu
    mov eax, page_table_l4
    mov cr3, eax ; load page table base address into CR3

    ; enable PAE 
    mov eax, cr4
    or eax, 1<<5 ; set PAE bit
    mov cr4, eax
    ; enable long mode
    mov ecx, 0xc0000080 ; MSR for EFER
    rdmsr
    or eax, 1<<8 ; set long mode bit
    wrmsr

    ; enable paging
    mov eax, cr0
    or eax, 1<<31 ; set paging bit
    mov cr0, eax
    ret

error:
    ; Print "ERR: X" where X is the error code
    mov dword [0xb8000], 0x4f524f45
    mov dword [0xb8004], 0x4f3a4f52
    mov dword [0xb8008], 0x4f204f20
    mov byte [0xb800c], al
    hlt

section .bss  ; The Cpu use esp register to point to the stack, so we need to reserve some space for it
align 4096
page_table_l4:
    resb 4096 ; reserve 4KB for L4 page table
page_table_l3:
    resb 4096 ; reserve 4KB for L3 page table
page_table_l2:
    resb 4096 ; reserve 4KB for L2 page table

stack_bottom:
    resb 4096 *4 ; reserve 16KB for stack
stack_top:
    


section .rodata
gdt64:
    dq 0; zero entry 
.code_segment: equ $ - gdt64
    dq (1<<43)|(1<<44)|(1<<47)|(1<<53) ; code segment descriptor
.pointer:
    dw - gdt64 - 1 ; limit
    dq gdt64 ; base
