/*******************************************************************************
 * system.c - core start-up
 ******************************************************************************/

#include <xc.h>
#include "system.h"

void System_Init(void)
{
    PRECONbits.PFMWS  = 2;      /* 2 flash wait states: needed above 120 MHz  */
    PRECONbits.PREFEN = 3;      /* prefetch for all addresses                 */
}
