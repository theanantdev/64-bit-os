#include "x86_64/port.h"

void port_wait()
{
    // Wait for an I/O operation to complete by writing to a dummy port
    port_outb(0x80, 0);
}
