/*******************************************************************************
 * main.c - Windows 7 style clock, PIC32MZ2048EFH144 side
 *
 *   DS3231 RTC on soft I2C (SDA RE6, SCL RE7), setup mode on the FPGA's
 *   320 x 240 screen, time packets to the FPGA clock module (640 x 480)
 *
 * Modules
 *   config_bits.c    configuration bits: 200 MHz from the 24 MHz oscillator
 *   system.c/h       clock constants, flash wait states
 *   delay.c/h        core-timer delays and millisecond clock
 *   board.c/h        pin map and pin set-up
 *   spi.c/h          SPI1 (FPGA link) and SPI2 drivers
 *   fpga_vga.c/h     frame-buffer interface - how the display works
 *   colors.h         RGB565 colours
 *   clock_app.c/h    run / setup / error screens and their state machine
 *   clock_link.c/h   MODE_VGA and the time packet for the FPGA clock module
 *   clock_config.h   clock options
 *   ds3231.c/h       RTC time and settings
 *   soft_i2c.c/h     bit-banged I2C with bus recovery
 *   buttons.c/h      debounce and auto-repeat
 *   clk_gfx.c/h      fills and anti-aliased text
 *   clk_calendar.c/h date arithmetic
 *   clk_font*.c/h    anti-aliased Open Sans fonts
 ******************************************************************************/

#include "system.h"
#include "board.h"
#include "fpga_vga.h"
#include "clock_app.h"

int main(void)
{
    System_Init();
    Board_Init();
    VGA_Init();                         /* 320 x 240 mode, waits for the FPGA */
    Clock_Init();

    for (;;)
    {
        Clock_Task();
    }
}
