/*******************************************************************************
 * buttons.c - debounced UP / DOWN / ENTER (RA2 / RA3 / RA4)
 ******************************************************************************/

#include <stdbool.h>
#include "board.h"
#include "buttons.h"

#define DEBOUNCE_MS      20u
#define REPEAT_DELAY_MS  450u       /* hold time before auto-repeat */
#define REPEAT_SLOW_MS   140u
#define REPEAT_FAST_MS   45u
#define FAST_AFTER_MS    2000u      /* held this long: fast repeat */

typedef struct
{
    BTN_EVENT event;
    bool      repeat;               /* auto-repeat while held */
    bool      raw;                  /* last sample, true = pressed */
    bool      down;                 /* debounced state */
    uint32_t  raw_ms;               /* time of the last raw change */
    uint32_t  down_ms;              /* time of the debounced press */
    uint32_t  next_ms;              /* next auto-repeat */
} BUTTON;

static BUTTON button[3] =
{
    { BTN_UP,    true,  false, false, 0, 0, 0 },    /* BUTTON1, RA2 */
    { BTN_DOWN,  true,  false, false, 0, 0, 0 },    /* BUTTON2, RA3 */
    { BTN_ENTER, false, false, false, 0, 0, 0 },    /* BUTTON3, RA4 */
};

BTN_EVENT Btn_Poll(uint32_t now)
{
    bool    pressed[3];
    uint8_t i;

    pressed[0] = BUTTON1_PRESSED();
    pressed[1] = BUTTON2_PRESSED();
    pressed[2] = BUTTON3_PRESSED();

    for (i = 0; i < 3u; i++)
    {
        BUTTON *b = &button[i];

        if (pressed[i] != b->raw)
        {
            b->raw    = pressed[i];
            b->raw_ms = now;
        }
        if (b->raw != b->down && now - b->raw_ms >= DEBOUNCE_MS)
        {
            b->down = b->raw;
            if (b->down)
            {
                b->down_ms = now;
                b->next_ms = now + REPEAT_DELAY_MS;
                return b->event;
            }
        }
        else if (b->down && b->repeat && (int32_t)(now - b->next_ms) >= 0)
        {
            b->next_ms = now + (now - b->down_ms >= FAST_AFTER_MS ? REPEAT_FAST_MS : REPEAT_SLOW_MS);
            return b->event;
        }
    }
    return BTN_NONE;
}
