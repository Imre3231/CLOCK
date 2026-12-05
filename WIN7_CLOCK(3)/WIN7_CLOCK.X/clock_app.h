/*******************************************************************************
 * clock_app.h - Windows 7 style clock: run mode and button-driven setup
 *
 * Call Clock_Init() after System_Init(), Board_Init() and VGA_Init(), then
 * Clock_Task() continuously from the main loop.
 ******************************************************************************/

#ifndef CLOCK_APP_H
#define CLOCK_APP_H

void Clock_Init(void);
void Clock_Task(void);      /* non-blocking except while a screen is drawn */

#endif /* CLOCK_APP_H */
