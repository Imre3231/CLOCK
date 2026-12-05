/*******************************************************************************
 * sim/xc.h - host-simulation stand-in for XC32's <xc.h> (compiled as C++)
 *
 * SET/CLR register writes go through sim_write(), so the I2C bus, MEMWR and
 * MODE_VGA models see every pin change; PORTxbits reads are computed.
 ******************************************************************************/
#pragma once
#include <stdint.h>

enum SimReg
{
    R_ANSELA, R_TRISA, R_LATA, R_CNPUA, R_CNPDA,
    R_TRISD, R_LATD,
    R_ANSELE, R_TRISE, R_LATE, R_CNPUE,
    R_ANSELG, R_TRISG, R_LATG,
    R_COUNT
};

extern uint32_t sim_reg[R_COUNT];
void     sim_write(int reg, uint32_t value);
uint32_t sim_core_count(void);
void     sim_spi1_write(uint32_t value);

struct SimSet { int r; void operator=(uint32_t m) const { sim_write(r, sim_reg[r] | m); } };
struct SimClr { int r; void operator=(uint32_t m) const { sim_write(r, sim_reg[r] & ~m); } };

#define ANSELACLR (SimClr{R_ANSELA})
#define TRISASET  (SimSet{R_TRISA})
#define TRISACLR  (SimClr{R_TRISA})
#define LATASET   (SimSet{R_LATA})
#define LATACLR   (SimClr{R_LATA})
#define CNPUASET  (SimSet{R_CNPUA})
#define CNPDASET  (SimSet{R_CNPDA})
#define TRISDSET  (SimSet{R_TRISD})
#define TRISDCLR  (SimClr{R_TRISD})
#define LATDCLR   (SimClr{R_LATD})
#define ANSELECLR (SimClr{R_ANSELE})
#define TRISESET  (SimSet{R_TRISE})
#define TRISECLR  (SimClr{R_TRISE})
#define LATECLR   (SimClr{R_LATE})
#define CNPUESET  (SimSet{R_CNPUE})
#define ANSELGCLR (SimClr{R_ANSELG})
#define TRISGSET  (SimSet{R_TRISG})
#define TRISGCLR  (SimClr{R_TRISG})
#define LATGSET   (SimSet{R_LATG})
#define LATGCLR   (SimClr{R_LATG})

struct SimPortA { unsigned RA2, RA3, RA4; };
struct SimPortE { unsigned RE5, RE6, RE7; };
SimPortA sim_porta(void);
SimPortE sim_porte(void);
#define PORTAbits (sim_porta())
#define PORTEbits (sim_porte())

/* Peripheral Pin Select, prefetch */
extern uint32_t RPD3R, SDI1R, RPG8R, SDI2R;
struct SimPrecon { unsigned PFMWS, PREFEN; };
extern SimPrecon PRECONbits;

/* SPI: BUF writes of SPI1 go to the FPGA model; RBF is always set */
struct SimSpiCon  { unsigned MSTEN, CKP, CKE, SMP, ON; };
struct SimSpiCon2 { unsigned IGNROV; };
struct SimSpiStat { unsigned SPIRBF, SPIROV; };
struct SimSpiBuf
{
    bool fpga;
    void operator=(uint32_t v) const { if (fpga) sim_spi1_write(v); }
    operator uint32_t() const { return 0xFF; }
};
extern uint32_t   SPI1CON, SPI1CON2, SPI1BRG, SPI2CON, SPI2CON2, SPI2BRG;
extern SimSpiCon  SPI1CONbits, SPI2CONbits;
extern SimSpiCon2 SPI1CON2bits, SPI2CON2bits;
extern SimSpiStat SPI1STATbits, SPI2STATbits;
#define SPI1BUF (SimSpiBuf{true})
#define SPI2BUF (SimSpiBuf{false})

#define _CP0_GET_COUNT() (sim_core_count())
