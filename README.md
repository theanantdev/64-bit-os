<!-- @format -->

# A Small 64-bit Operating System from Scratch

I am building a small educational operating system for x86_64. The goal is to understand how a computer starts running a kernel, how the kernel talks to hardware, and how a simple interactive text console can be built without relying on another operating system.

This article explains the project from its boot files through its keyboard input path. The project is an early kernel: it can boot through GRUB, initialize a basic 64-bit execution environment, print to VGA text memory, read the real-time clock, and receive basic PS/2 keyboard input. It is not yet a general-purpose operating system. In particular, it does not have a process model, a filesystem, a command shell, a full-screen editor, or a graphical user interface.

**Source code:** [64-bit-os](https://github.com/theanantdev/64-bit-os)

## 1. Project layout

The source is split into interfaces and implementations:

```text
src/
  intf/                 Public headers shared across the kernel
    keyboard.h
    print.h
    x86_64/              Architecture-specific interfaces
  impl/
    kernel/main.c        Kernel entry point and top-level behavior
    x86_64/              x86_64 drivers and low-level routines
      boot/              Multiboot header and boot transition code
targets/x86_64/
  linker.ld              Kernel link layout
  iso/boot/grub/grub.cfg GRUB menu entry
buildenv/                Cross-compiler Docker build environment
Makefile                  Kernel and ISO build rules
README.md                 Build and run instructions
```

The `intf` headers define interfaces such as `print_char()` and `keyboard_init()`. The `impl` files provide their implementations. This makes the boundary between generic kernel behavior and machine-specific operations easier to see.

## 2. Building a freestanding kernel

Ordinary application programs rely on an operating system for startup code, memory allocation, files, and system calls. A kernel cannot assume those services exist. This project compiles its C code in freestanding mode and uses a cross-compiler that targets `x86_64-elf`.

The Dockerfile builds a matching GNU Binutils and GCC toolchain, then installs NASM, GRUB utilities, and ISO tooling. The Makefile compiles C and NASM sources into object files, links the kernel with the project linker script, copies the kernel into the ISO tree, and runs `grub-mkrescue` to create a bootable ISO.

The documented workflow is:

```sh
docker build -t 64-bit-os -f buildenv/Dockerfile .
docker run --rm -it -v "$(pwd)":/root/env 64-bit-os
make build-x86_64
```

The output ISO is `dist/x86_64/kernels.iso`. It can be launched in QEMU with:

```sh
qemu-system-x86_64 -cdrom dist/x86_64/kernels.iso
```

The user reports successfully building the project. Building the ISO confirms that the build steps completed; booting it in an emulator or on hardware is a separate runtime check.

## 3. GRUB and the Multiboot2 header

GRUB needs to recognize the kernel image and know how to transfer control to it. `src/impl/x86_64/boot/header.asm` defines a Multiboot2 header containing the magic value, architecture, header length, checksum, and end tag. The linker script keeps that header in the `.boot` section and places the image at the 1 MiB address commonly used for kernels.

The GRUB configuration in `targets/x86_64/iso/boot/grub/grub.cfg` selects `/boot/kernel.bin` and loads it with the `multiboot2` command. The linker script declares `start` as the entry point, matching the 32-bit assembly boot routine.

## 4. From 32-bit entry to 64-bit mode

The CPU begins at `start` in `src/impl/x86_64/boot/main.asm`. That routine sets up a temporary stack and checks three things:

1. GRUB passed the expected Multiboot magic value.
2. The processor supports CPUID.
3. The processor advertises long-mode support.

If a check fails, the boot code writes a short error marker to VGA memory and halts. If the checks pass, it prepares page tables, enables PAE and paging, enables long mode through the `EFER` model-specific register, loads a GDT, and makes a far jump to `long_mode_start`.

`src/impl/x86_64/boot/main64.asm` establishes the data segment registers and calls `kernel_main()`.

The intended path is:

```text
GRUB loads kernel
       ↓
Multiboot2 entry: start (32-bit)
       ↓
CPU checks, page tables, paging, long mode, GDT
       ↓
long_mode_start (64-bit)
       ↓
kernel_main()
```

Page tables translate virtual addresses to physical addresses. The boot code reserves aligned memory for the initial tables and stack. Its page-table loop is the mechanism that fills the initial large-page mappings; that low-level mapping code is a key area to inspect and validate when extending the kernel, because an incorrect page size or address stride can prevent memory-mapped devices and kernel code from appearing at the expected addresses.

## 5. Kernel entry and idle loop

`src/impl/kernel/main.c` is the first C-level kernel code. It clears the display, prints a welcome message, reads seconds from the RTC, registers the keyboard callback, and initializes keyboard interrupts.

```c
void kernel_main(void)
{
    print_clear();
    print_set_color(PRINT_COLOR_WHITE, PRINT_COLOR_BLACK);
    print_string("Welcome to the 64-bit OS!\n");

    uint8_t seconds = rtc_seconds();
    print_string("Current seconds from RTC: ");
    print_uint64_dec(seconds);
    print_newline();

    keyboard_set_handler(handle_input);
    keyboard_init();

    while (1) {
        asm volatile ("hlt");
    }
}
```

`hlt` pauses the processor until an interrupt wakes it. The keyboard interrupt can then run, handle a key, and return to the idle loop. This is a basic idle strategy; the project does not yet have a scheduler or multiple tasks.

## 6. VGA text console

`src/impl/x86_64/print.c` writes directly to the VGA text buffer at physical address `0xB8000`. In the classic text mode used here, the display is 80 columns by 25 rows. Each cell stores a character and an attribute byte describing its foreground and background colors.

The console tracks a row, column, and current color. `print_char()` writes a character and advances the cursor position. A newline starts the next row. At the bottom of the display, the code copies rows upward and clears the last row. `print_clear()` blanks the screen and resets the tracked cursor. `print_backspace()` moves back one cell and replaces it with a space.

The same module includes helpers for printing unsigned 64-bit integers in decimal, hexadecimal, and binary. These routines are useful in a freestanding environment because there is no standard C library `printf()` available to the kernel.

This is a software-tracked cursor: the implementation tracks where to write, but does not program the hardware cursor. Backspace is a simple console operation and is not yet a complete editable line buffer.

## 7. Port I/O and hardware access

The x86 architecture exposes some devices through I/O ports. `src/impl/x86_64/port_.asm` implements the privileged `in` and `out` instructions. The C wrappers in `port.h` and `port.c` provide typed interfaces such as `port_inb()` and `port_outb()`.

For example, the PS/2 keyboard data is read from port `0x60`. The RTC uses ports `0x70` and `0x71`. These operations must run in kernel privilege level; they are not ordinary application-level reads from memory.

## 8. Interrupts, the IDT, and the PIC

Hardware devices notify the CPU using interrupts. The Interrupt Descriptor Table (IDT) tells the CPU which handler to call for each interrupt vector. `src/impl/x86_64/idt.c` builds a 256-entry IDT and installs a gate for keyboard vector `0x21`.

The legacy Programmable Interrupt Controller (PIC) initially maps hardware IRQs to vectors that conflict with CPU exceptions. `pic_remap()` changes the master PIC offset to `0x20` and the slave offset to `0x28`. This makes IRQ1, the keyboard, use vector `0x21`. It then unmasks the keyboard IRQ while leaving other IRQs masked. After handling the keyboard, the kernel sends an End Of Interrupt (EOI) command to the master PIC so it can deliver later interrupts.

The assembly wrapper in `idt_.asm` saves general-purpose registers, aligns the stack before calling the C handler, restores the saved state, and returns from the interrupt with `iretq`. This wrapper is necessary because the CPU's interrupt entry is not the same as a normal C function call.

The IDT currently installs a keyboard gate only. It does not yet provide general exception handlers (for example, page fault or general protection fault handlers) or timer handling. Expanding the IDT safely is an important next step for kernel debugging and reliability.

## 9. PS/2 keyboard input

The keyboard input path crosses several layers:

```text
Physical or emulated key press
       ↓
PS/2 controller produces a scan code
       ↓
PIC raises IRQ1, delivered at vector 0x21
       ↓
IDT wrapper saves state and calls C
       ↓
PS/2 driver reads port 0x60
       ↓
Keyboard driver parses scan code and modifier state
       ↓
Kernel callback converts the event to a console action
       ↓
VGA console displays or erases a character
```

The current driver uses the Set 1 scan-code layout. A key press is a make event; a release is a break event. The high bit of the scan byte marks release. The `0xE0` prefix marks an extended scan code. `KeyboardEvent` keeps the event type and a 16-bit scan code so extended-key information can be retained.

The keyboard mapping includes letters, number-row digits, common punctuation, Tab, Enter, Backspace, and Space. Shift selects the shifted character table. Caps Lock changes letter case. The kernel callback converts make events to characters, sends ordinary characters to `print_char()`, and sends Backspace to `print_backspace()`.

This provides basic typing on the console. Extended keys are identified but do not yet provide cursor movement. There is no line input buffer, command prompt, command history, key repeat policy, layout selection, or full-screen editor.

## 10. Real-time clock

`src/impl/x86_64/rtc.c` reads the seconds field from the CMOS real-time clock. It waits while the device indicates that an update is in progress, reads seconds twice to avoid observing a changing value, and checks whether the RTC is configured for binary or BCD data. BCD values are converted to ordinary decimal digits.

The kernel prints the seconds value at startup. The project does not yet implement a full date/time API, timezone handling, or periodic clock interrupts.

## 11. What this kernel can and cannot do today

The source currently contains the foundation for:

- Booting a Multiboot2 kernel through GRUB.
- Entering x86_64 long mode with initial paging and a GDT.
- Writing colored text to the VGA text buffer.
- Printing unsigned integer values without a C standard library.
- Reading the RTC seconds value.
- Receiving basic PS/2 keyboard input through IRQ1.
- Displaying typed characters and deleting the previous console cell with Backspace.

It does not currently contain:

- A shell or command execution system.
- A full line editor or text editor.
- Filesystem, disk, or persistent storage support.
- Dynamic memory allocation or virtual memory management beyond early boot mappings.
- Processes, threads, or a scheduler.
- General exception reporting and recovery.
- USB keyboard support, graphics, networking, or userspace applications.

These distinctions matter: a successful kernel build proves that the build pipeline produced an ISO, but it does not by itself prove each runtime path works on every emulator or physical machine.

## 12. Useful next milestones

The next steps that build naturally on this code are:

1. Add exception handlers that print the vector and error code, especially for page faults and general protection faults.
2. Validate the GDT selectors, IDT gates, stack alignment, and page-table mappings under QEMU.
3. Add a line-input buffer so Backspace edits buffered input and Enter can submit a complete line.
4. Support extended keys such as arrows and implement cursor movement.
5. Add a command prompt with a few built-in commands.
6. Add a physical memory map and allocator before attempting dynamic kernel structures.
7. Add timer interrupts and a scheduler only after the interrupt foundation is robust.
8. Add storage and filesystem support when the memory and driver foundations are ready.

## Closing

This project is a small but practical way to learn how an operating system begins: a bootloader loads a kernel, assembly prepares the processor, C code initializes simple services, and device interrupts connect hardware events to kernel behavior.

The most rewarding part so far has been connecting the full keyboard path—from a scan code arriving at a hardware port to a character appearing in the VGA console. There is much more to build, but each layer makes the machine a little less mysterious.
