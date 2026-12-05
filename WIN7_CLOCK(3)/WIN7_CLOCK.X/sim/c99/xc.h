/* sim/c99/xc.h - plain-C stand-in for <xc.h>, for a strict C99 syntax check */
#ifndef SIM_C99_XC_H
#define SIM_C99_XC_H
#include <stdint.h>
typedef struct { unsigned RA2 : 1, RA3 : 1, RA4 : 1; } SIM_PORTA;
typedef struct { unsigned RE5 : 1, RE6 : 1, RE7 : 1; } SIM_PORTE;
typedef struct { unsigned PFMWS : 3, PREFEN : 2; } SIM_PRECON;
typedef struct { unsigned MSTEN : 1, CKP : 1, CKE : 1, SMP : 1, ON : 1; } SIM_SPICON;
typedef struct { unsigned IGNROV : 1; } SIM_SPICON2;
typedef struct { unsigned SPIRBF : 1, SPIROV : 1; } SIM_SPISTAT;
extern volatile SIM_PORTA PORTAbits;
extern volatile SIM_PORTE PORTEbits;
extern volatile SIM_PRECON PRECONbits;
extern volatile uint32_t ANSELACLR, TRISASET, TRISACLR, LATASET, LATACLR, CNPUASET, CNPDASET;
extern volatile uint32_t TRISDSET, TRISDCLR, LATDCLR;
extern volatile uint32_t ANSELECLR, TRISESET, TRISECLR, LATECLR, CNPUESET;
extern volatile uint32_t ANSELGCLR, TRISGSET, TRISGCLR, LATGSET, LATGCLR;
extern volatile uint32_t RPD3R, SDI1R, RPG8R, SDI2R;
extern volatile uint32_t SPI1CON, SPI1CON2, SPI1BRG, SPI1BUF, SPI2CON, SPI2CON2, SPI2BRG, SPI2BUF;
extern volatile SIM_SPICON SPI1CONbits, SPI2CONbits;
extern volatile SIM_SPICON2 SPI1CON2bits, SPI2CON2bits;
extern volatile SIM_SPISTAT SPI1STATbits, SPI2STATbits;
extern volatile uint32_t CP0_COUNT;
#define _CP0_GET_COUNT() (CP0_COUNT)
#endif
