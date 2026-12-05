/*******************************************************************************
 * clock_config.h - Windows 7 clock options (pins are in board.h)
 ******************************************************************************/

#ifndef CLOCK_CONFIG_H
#define CLOCK_CONFIG_H

/* 0: the PIC shows a text clock on the 320 x 240 screen (until the FPGA
 *    clock module exists)
 * 1: run mode switches MODE_VGA to 640 x 480 and the FPGA draws the clock
 *    from the SPI time packets (clock_link.h) */
#ifndef CLOCK_FPGA_RENDER
#define CLOCK_FPGA_RENDER       0
#endif

#define CLK_RTC_POLL_MS         20u         /* seconds-change detection latency     */
#define CLK_SETUP_TIMEOUT_MS    60000u      /* no key for 60 s: leave setup unsaved */
#define CLK_DREQ_TIMEOUT_MS     20u         /* drop a packet if DREQ stays low      */
#define CLK_FPGA_STOP_MS        50u         /* after RUN = 0, before the PIC draws  */

/* Defaults until settings are saved in setup mode */
#define CLK_DEFAULT_WIDE        0           /* 1: 16:9 monitor                      */
#define CLK_DEFAULT_HOUR12      1           /* 1: "8:38:02 AM" as on Windows 7      */
#define CLK_DEFAULT_MONDAY      1           /* 1: calendar weeks start on Monday    */

/* Calendar grid: a month that starts on the first weekday still gets one
 * row of the previous month (Windows month-calendar layout) */
#define CLK_CAL_FULL_LEAD_ROW   1

#endif /* CLOCK_CONFIG_H */
