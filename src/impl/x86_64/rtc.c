#include "x86_64/rtc.h"

#define PORT_RTC_COMMAND 0x70
#define PORT_RTC_DATA 0x71
#define RTC_REGISTER_SECOND 0x00
#define RTC_REGISTER_STATUS_A 0x0A
#define RTC_REGISTER_STATUS_B 0x0B
#define RTC_UPDATE_IN_PROGRESS_FLAG (1 << 7) // Bit 7 of Status Register A indicates update-in-progress
#define RTC_DATA_MODE (1 << 2)               // Bit 2 of Status Register B indicates data mode (1 for binary, 0 for BCD)
uint8_t rtc_read_register(uint8_t reg)
{
    port_outb(PORT_RTC_COMMAND, reg);
    return port_inb(PORT_RTC_DATA);
}
void rtc_wait()
{
    while (rtc_read_register(RTC_REGISTER_STATUS_A) & RTC_UPDATE_IN_PROGRESS_FLAG)
    {
        // Wait for the update-in-progress flag to clear
    }
}

uint8_t rtc_is_bcd()
{
    return !(rtc_read_register(RTC_REGISTER_STATUS_B) & RTC_DATA_MODE); // If the data mode bit is not set, it's BCD
}

uint8_t rtc_seconds()
{
    uint8_t seconds_a;
    uint8_t seconds_b;
    uint8_t is_bcd = rtc_is_bcd();
    do
    {
        rtc_wait();
        seconds_a = rtc_read_register(RTC_REGISTER_SECOND);
        rtc_wait();
        seconds_b = rtc_read_register(RTC_REGISTER_SECOND);
    } while (seconds_a != seconds_b);
    if (is_bcd)
    {
        return (seconds_b & 0x0F) + ((seconds_b & 0xF0) >> 4) * 10; // Convert BCD to binary
    }
    return seconds_b;
}