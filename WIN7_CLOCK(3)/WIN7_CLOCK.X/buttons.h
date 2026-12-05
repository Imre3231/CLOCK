/*******************************************************************************
 * buttons.h - debounced UP / DOWN / ENTER (RA2 / RA3 / RA4)
 *
 * UP and DOWN repeat while held: after 0.45 s every 140 ms, after 2 s every
 * 45 ms. Pins are set up in Board_Init().
 ******************************************************************************/

#ifndef BUTTONS_H
#define BUTTONS_H

#include <stdint.h>

typedef enum
{
    BTN_NONE = 0,
    BTN_UP,                     /* RA2: value + 1 */
    BTN_DOWN,                   /* RA3: value - 1 */
    BTN_ENTER
} BTN_EVENT;

/* At most one event per call; now_ms from Delay_GetMs(). */
BTN_EVENT Btn_Poll(uint32_t now_ms);

#endif /* BUTTONS_H */
