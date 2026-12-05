/*******************************************************************************
 * soft_i2c.c - bit-banged I2C master, SDA = RE6 (pin 4), SCL = RE7 (pin 5)
 *
 * Open drain by TRIS (board.h): LAT stays 0, TRIS = 0 pulls a line low,
 * TRIS = 1 releases it to the pull-up. PORTE reads the real line level.
 ******************************************************************************/

#include "board.h"
#include "delay.h"
#include "soft_i2c.h"

#define HALF_BIT_US     5u          /* ~100 kHz SCL */
#define STRETCH_MAX_US  1000u       /* longest SCL low time accepted from a slave */

static bool fault;                  /* SCL stuck low during the current transfer */

static void half_bit(void)
{
    Delay_us(HALF_BIT_US);
}

/* Releases SCL and waits until it is really high (rise time, clock stretching) */
static void scl_release(void)
{
    uint32_t waited = 0;

    I2C_SCL_RELEASE();
    while (!I2C_SCL_IN())
    {
        if (++waited > STRETCH_MAX_US)
        {
            fault = true;
            return;
        }
        Delay_us(1);
    }
}

void SoftI2C_Recover(void)
{
    uint8_t i;

    I2C_SDA_RELEASE();
    scl_release();
    half_bit();
    for (i = 0; i < 9u && !I2C_SDA_IN(); i++)   /* clock out the byte a slave still sends */
    {
        I2C_SCL_LOW();
        half_bit();
        scl_release();
        half_bit();
    }
    I2C_SDA_LOW();                  /* START then STOP with SCL high resets all slaves */
    half_bit();
    I2C_SDA_RELEASE();
    half_bit();
}

/* START from an idle bus; false if a slave holds SDA low */
static bool start(void)
{
    fault = false;
    I2C_SDA_RELEASE();
    scl_release();
    half_bit();
    if (fault || !I2C_SDA_IN())
    {
        return false;
    }
    I2C_SDA_LOW();
    half_bit();
    I2C_SCL_LOW();
    half_bit();
    return true;
}

/* Repeated START; SCL is low on entry */
static void restart(void)
{
    I2C_SDA_RELEASE();
    half_bit();
    scl_release();
    half_bit();
    I2C_SDA_LOW();
    half_bit();
    I2C_SCL_LOW();
    half_bit();
}

/* STOP; SCL is low on entry */
static void stop(void)
{
    I2C_SDA_LOW();
    half_bit();
    scl_release();
    half_bit();
    I2C_SDA_RELEASE();
    half_bit();
}

/* Sends one byte; true if the slave acknowledged */
static bool write_byte(uint8_t byte)
{
    uint8_t mask;
    bool    ack;

    for (mask = 0x80u; mask; mask >>= 1)
    {
        if (byte & mask)
        {
            I2C_SDA_RELEASE();
        }
        else
        {
            I2C_SDA_LOW();
        }
        half_bit();
        scl_release();
        half_bit();
        I2C_SCL_LOW();
    }
    I2C_SDA_RELEASE();              /* slave drives the ACK bit */
    half_bit();
    scl_release();
    half_bit();
    ack = !I2C_SDA_IN();
    I2C_SCL_LOW();
    return ack && !fault;
}

/* Receives one byte; ack = true for every byte except the last */
static uint8_t read_byte(bool ack)
{
    uint8_t byte = 0;
    uint8_t i;

    I2C_SDA_RELEASE();
    for (i = 0; i < 8u; i++)
    {
        half_bit();
        scl_release();
        half_bit();
        byte = (uint8_t)((byte << 1) | (I2C_SDA_IN() ? 1u : 0u));
        I2C_SCL_LOW();
    }
    if (ack)
    {
        I2C_SDA_LOW();
    }
    half_bit();
    scl_release();
    half_bit();
    I2C_SCL_LOW();
    I2C_SDA_RELEASE();
    return byte;
}

static bool write_regs(uint8_t dev, uint8_t reg, const uint8_t *buf, uint8_t n)
{
    bool    ok = start() && write_byte((uint8_t)(dev << 1)) && write_byte(reg);
    uint8_t i;

    for (i = 0; ok && i < n; i++)
    {
        ok = write_byte(buf[i]);
    }
    stop();
    return ok && !fault;
}

static bool read_regs(uint8_t dev, uint8_t reg, uint8_t *buf, uint8_t n)
{
    bool    ok = start() && write_byte((uint8_t)(dev << 1)) && write_byte(reg);
    uint8_t i;

    if (ok)
    {
        restart();
        ok = write_byte((uint8_t)((dev << 1) | 1u));
    }
    for (i = 0; ok && i < n; i++)
    {
        buf[i] = read_byte(i + 1u < n);
    }
    stop();
    return ok && !fault;
}

bool SoftI2C_WriteRegs(uint8_t dev, uint8_t reg, const uint8_t *buf, uint8_t n)
{
    if (write_regs(dev, reg, buf, n))
    {
        return true;
    }
    SoftI2C_Recover();
    return write_regs(dev, reg, buf, n);
}

bool SoftI2C_ReadRegs(uint8_t dev, uint8_t reg, uint8_t *buf, uint8_t n)
{
    if (read_regs(dev, reg, buf, n))
    {
        return true;
    }
    SoftI2C_Recover();
    return read_regs(dev, reg, buf, n);
}
