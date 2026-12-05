// sim.cpp - host simulation of WIN7_CLOCK (all project sources except main.c, compiled as C++)
//
// Models: PIC32 ports A/D/E/G, the FPGA pixel interface (5 SPI1 bytes then a
// MEMWR strobe -> frame buffer, other bytes = stream), a bit-level DS3231 I2C
// slave with its own timekeeping, I2C timing limits (100 kHz) and buttons.
// Usage: sim <scenario> [outdir]
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "xc.h"
#include "system.h"
#include "board.h"
#include "fpga_vga.h"
#include "clock_app.h"
#include "clock_link.h"
#include "clk_calendar.h"

// ---- time and checks --------------------------------------------------------------
static const uint64_t TPS = 100000000ULL;   // core timer ticks per second
static uint64_t ticks;
static double secs() { return (double)ticks / TPS; }

static int failures;
static void check(bool ok, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    printf("  [%s] ", ok ? "ok" : "FAIL");
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
    if (!ok) failures++;
}

// ---- DS3231 model -------------------------------------------------------------------
static int bcd(int v) { return ((v / 10) << 4) | (v % 10); }
static int bin(int b) { return (b >> 4) * 10 + (b & 15); }
static int dim(int y, int m)
{
    static const int d[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return (m == 2 && y % 4 == 0) ? 29 : d[m - 1];
}

struct Ds3231
{
    bool present = true;
    int  sec = 0, min = 0, hour = 0, day = 1, month = 1, year = 0, dow = 1;
    uint8_t reg[0x13] = {};
    uint64_t next_tick = TPS;
    int  time_writes = 0;

    enum Mode { IDLE, ADDR, WRITE, READ } mode = IDLE;
    bool sda_low = false, in_ack = false, rw = false, reg_set = false, master_ack = false;
    int  bit = 0;
    uint8_t shift = 0, ptr = 0, cur = 0;
    uint8_t snap[7] = {};

    Ds3231() { reg[0x0E] = 0x1C; reg[0x0F] = 0x88; }      // power-on: OSF=1, EN32kHz=1

    void set(int y, int mo, int d, int h, int mi, int s, bool osf)
    {
        year = y; month = mo; day = d; hour = h; min = mi; sec = s;
        dow = Cal_Weekday((uint8_t)y, (uint8_t)mo, (uint8_t)d) + 1;
        reg[0x0F] = (uint8_t)(osf ? 0x88 : 0x08);
    }
    void advance()
    {
        if (++sec < 60) return;
        sec = 0;
        if (++min < 60) return;
        min = 0;
        if (++hour < 24) return;
        hour = 0;
        dow = dow % 7 + 1;
        if (++day <= dim(year, month)) return;
        day = 1;
        if (++month <= 12) return;
        month = 1;
        year = (year + 1) % 100;
    }
    void update(uint64_t now) { while (now >= next_tick) { next_tick += TPS; advance(); } }
    uint8_t read(uint8_t r) const { return r < 7 ? snap[r] : reg[r]; }
    void write(uint8_t r, uint8_t v)
    {
        switch (r)
        {
        case 0: sec = bin(v & 0x7F); next_tick = ticks + TPS; break;   // countdown restarts
        case 1: min = bin(v & 0x7F); break;
        case 2: hour = (v & 0x40) ? bin(v & 0x1F) % 12 + ((v & 0x20) ? 12 : 0) : bin(v & 0x3F); break;
        case 3: dow = v & 7; break;
        case 4: day = bin(v & 0x3F); break;
        case 5: month = bin(v & 0x1F); break;
        case 6: year = bin(v); break;
        case 0x0F: reg[r] = (uint8_t)((reg[r] & v & 0x83) | (v & 0x08) | (reg[r] & 0x04)); break;
        case 0x11: case 0x12: break;                                    // temperature, read-only
        default: reg[r] = v; break;
        }
        if (r <= 6) time_writes++;
    }

    // I2C slave, driven by bus edges
    void start()
    {
        mode = ADDR; bit = 0; shift = 0; in_ack = false; sda_low = false;
        uint8_t t[7] = { (uint8_t)bcd(sec), (uint8_t)bcd(min), (uint8_t)bcd(hour), (uint8_t)dow,
                         (uint8_t)bcd(day), (uint8_t)bcd(month), (uint8_t)bcd(year) };
        memcpy(snap, t, 7);                                             // user buffer latched on START
    }
    void stop() { mode = IDLE; in_ack = false; sda_low = false; }
    void load()
    {
        cur = read(ptr);
        ptr = (uint8_t)((ptr + 1) % 0x13);
        sda_low = !(cur & 0x80);
    }
    void rise(bool sda)
    {
        if (mode == IDLE) return;
        if (in_ack) { if (mode == READ) master_ack = !sda; return; }
        if (mode != READ) shift = (uint8_t)((shift << 1) | (sda ? 1 : 0));
        bit++;
    }
    void fall()
    {
        if (mode == IDLE) return;
        if (!in_ack && bit == 8)                    // 9th clock: acknowledge
        {
            in_ack = true;
            if (mode == ADDR)
            {
                if (present && (shift >> 1) == 0x68) { sda_low = true; rw = shift & 1; }
                else { mode = IDLE; sda_low = false; }
            }
            else if (mode == WRITE)
            {
                sda_low = true;
                if (!reg_set) { ptr = shift; reg_set = true; }
                else { write(ptr, shift); ptr = (uint8_t)((ptr + 1) % 0x13); }
            }
            else sda_low = false;                   // master drives ACK/NACK
            return;
        }
        if (in_ack)                                 // end of the 9th clock
        {
            in_ack = false; bit = 0; shift = 0;
            if (mode == ADDR) { if (rw) { mode = READ; load(); } else { mode = WRITE; reg_set = false; sda_low = false; } }
            else if (mode == WRITE) sda_low = false;
            else if (master_ack) load();
            else { mode = IDLE; sda_low = false; }
            return;
        }
        if (mode == READ) sda_low = !((cur >> (7 - bit)) & 1);
    }
} ds;

// ---- pins and the I2C bus -----------------------------------------------------------
uint32_t sim_reg[R_COUNT];
static const uint32_t SDA = 1u << 6, SCL = 1u << 7, DREQ = 1u << 5, MODE = 1u << 15, MEMWR = 1u << 0;
static const uint32_t BTN_BIT[3] = { 1u << 2, 1u << 3, 1u << 4 };  // UP RA2, DOWN RA3, ENTER RA4
enum { UP, DOWN, ENTER };
static bool btn[3];
static bool dreq = true;

struct Bus
{
    bool scl = true, sda = true;
    uint64_t t_rise = 0, t_fall = 0, t_sda = 0, t_stop = 0;
    int timing_errors = 0, contention = 0, starts = 0;
} bus;

static void timing(bool ok, const char *what, uint64_t dt)
{
    if (!ok && bus.timing_errors++ < 10) printf("  I2C timing: %s %.2f us\n", what, dt / 100.0);
}

static bool line_scl() { return (sim_reg[R_TRISE] & SCL) || (sim_reg[R_LATE] & SCL); }
static bool line_sda()
{
    bool drive = !(sim_reg[R_TRISE] & SDA);
    if (drive && (sim_reg[R_LATE] & SDA) && ds.sda_low) bus.contention++;
    return !((drive && !(sim_reg[R_LATE] & SDA)) || ds.sda_low);
}

static void bus_update()
{
    for (int pass = 0; pass < 3; pass++)
    {
        bool scl = line_scl(), sda = line_sda();
        if (scl == bus.scl && sda == bus.sda) return;
        if (sda != bus.sda)
        {
            if (bus.scl && scl && !sda)             // START / repeated START
            {
                timing(ticks - bus.t_rise >= 470, "tSU;STA", ticks - bus.t_rise);
                timing(ticks - bus.t_stop >= 470 || bus.starts == 0, "tBUF", ticks - bus.t_stop);
                bus.starts++;
                ds.start();
            }
            else if (bus.scl && scl && sda)         // STOP
            {
                timing(ticks - bus.t_rise >= 400, "tSU;STO", ticks - bus.t_rise);
                bus.t_stop = ticks;
                ds.stop();
            }
            bus.t_sda = ticks;
        }
        bool rise = !bus.scl && scl, fall = bus.scl && !scl;
        bus.scl = scl;
        bus.sda = sda;
        if (rise)
        {
            timing(ticks - bus.t_fall >= 470, "tLOW", ticks - bus.t_fall);
            timing(ticks - bus.t_sda >= 25, "tSU;DAT", ticks - bus.t_sda);
            bus.t_rise = ticks;
            ds.rise(sda);
        }
        if (fall)
        {
            timing(ticks - bus.t_rise >= 400, "tHIGH", ticks - bus.t_rise);
            bus.t_fall = ticks;
            ds.fall();
        }
    }
}

// ---- FPGA model: pixel writes, stream bytes, MODE_VGA ------------------------------
static uint16_t fb[320 * 240];
static long pixels, bad_pixels, short_strobes;
struct SpiByte { double t; uint8_t v; int mode; };
static std::vector<SpiByte> pending, stream;
struct ModeEvent { double t; int level; };
static std::vector<ModeEvent> mode_log;

static int mode_level() { return (sim_reg[R_TRISG] & MODE) ? -1 : (sim_reg[R_LATG] & MODE) ? 1 : 0; }

static void memwr_strobe()                          // the last 5 bytes are a pixel
{
    size_t n = pending.size();
    if (n < 5) { short_strobes++; pending.clear(); return; }
    stream.insert(stream.end(), pending.begin(), pending.end() - 5);
    const SpiByte *p = &pending[n - 5];
    uint32_t addr = ((uint32_t)p[0].v << 16) | ((uint32_t)p[1].v << 8) | p[2].v;
    if (addr < 320u * 240u) { fb[addr] = (uint16_t)((p[3].v << 8) | p[4].v); pixels++; }
    else bad_pixels++;
    pending.clear();
}

void sim_spi1_write(uint32_t v)
{
    pending.push_back({ secs(), (uint8_t)v, mode_level() });
    ticks += 16;                                    // 8 bits at 50 MHz
}

void sim_write(int r, uint32_t v)
{
    uint32_t old = sim_reg[r];
    int old_mode = mode_level();
    sim_reg[r] = v;
    if (r == R_TRISE || r == R_LATE) bus_update();
    if (r == R_LATA && !(old & MEMWR) && (v & MEMWR) && !(sim_reg[R_TRISA] & MEMWR)) memwr_strobe();
    if ((r == R_TRISG || r == R_LATG) && mode_level() != old_mode) mode_log.push_back({ secs(), mode_level() });
}

uint32_t sim_core_count(void)
{
    ticks += 8;
    ds.update(ticks);
    return (uint32_t)ticks;
}

// UP/DOWN switch to 3.3 V, ENTER to GND; no external resistors, so a released
// button reads its rest level only through the right internal pull (else: pressed)
SimPortA sim_porta(void)
{
    uint32_t v = 0;
    sim_core_count();
    for (int i = 0; i < 3; i++)
    {
        uint32_t b = BTN_BIT[i];
        bool high_when_pressed = i != ENTER;
        bool rest_ok = high_when_pressed ? (sim_reg[R_CNPDA] & b) && !(sim_reg[R_CNPUA] & b)
                                         : (sim_reg[R_CNPUA] & b) && !(sim_reg[R_CNPDA] & b);
        bool pressed = btn[i] || !rest_ok;
        if (pressed == high_when_pressed) v |= b;
    }
    v &= ~sim_reg[R_ANSELA];                        // analog pins read 0
    return SimPortA{ (v >> 2) & 1u, (v >> 3) & 1u, (v >> 4) & 1u };
}

SimPortE sim_porte(void)
{
    SimPortE p;
    sim_core_count();
    p.RE5 = dreq && !(sim_reg[R_ANSELE] & DREQ);    // analog pins read 0
    p.RE6 = line_sda() && !(sim_reg[R_ANSELE] & SDA);
    p.RE7 = line_scl() && !(sim_reg[R_ANSELE] & SCL);
    return p;
}

uint32_t RPD3R, SDI1R, RPG8R, SDI2R;
SimPrecon PRECONbits;
uint32_t   SPI1CON, SPI1CON2, SPI1BRG, SPI2CON, SPI2CON2, SPI2BRG;
SimSpiCon  SPI1CONbits, SPI2CONbits;
SimSpiCon2 SPI1CON2bits, SPI2CON2bits;
SimSpiStat SPI1STATbits = { 1, 0 }, SPI2STATbits = { 1, 0 };

// ---- helpers ----------------------------------------------------------------------
static std::string outdir = ".";

static void shot(const char *name)
{
    std::string path = outdir + "/" + name + ".ppm";
    FILE *f = fopen(path.c_str(), "wb");
    fprintf(f, "P6\n320 240\n255\n");
    for (int i = 0; i < 320 * 240; i++)
    {
        uint16_t c = fb[i];
        unsigned char rgb[3] = { (unsigned char)(((c >> 11) & 31) * 255 / 31),
                                 (unsigned char)(((c >> 5) & 63) * 255 / 63),
                                 (unsigned char)((c & 31) * 255 / 31) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("  screenshot %s.ppm at t=%.2f s\n", name, secs());
}

static void run_ms(double ms)
{
    uint64_t end = ticks + (uint64_t)(ms * TPS / 1000);
    while (ticks < end)
    {
        Clock_Task();
        ticks += 5000;                              // main-loop pass
    }
}

static void press(int b, double hold_ms = 80, double gap_ms = 120)
{
    btn[b] = true;
    run_ms(hold_ms);
    btn[b] = false;
    run_ms(gap_ms);
}

static void boot()                                  // what main() does
{
    for (int r = 0; r < R_COUNT; r++) sim_reg[r] = 0;
    sim_reg[R_ANSELA] = sim_reg[R_ANSELE] = sim_reg[R_ANSELG] = 0xFFFF;   // analog after reset
    sim_reg[R_TRISA] = sim_reg[R_TRISD] = sim_reg[R_TRISE] = sim_reg[R_TRISG] = 0xFFFF;
    sim_reg[R_LATE] = SDA | SCL;                                          // LAT not yet cleared
    bus.scl = line_scl();
    bus.sda = line_sda();
    System_Init();
    Board_Init();
    VGA_Init();
    Clock_Init();
}

static void rtc_line(const char *tag)
{
    printf("  RTC %s: 20%02d-%02d-%02d %02d:%02d:%02d dow=%d status=%02X alarm2=%02X %02X %02X\n", tag,
           ds.year, ds.month, ds.day, ds.hour, ds.min, ds.sec, ds.dow, ds.reg[0x0F],
           ds.reg[0x0B], ds.reg[0x0C], ds.reg[0x0D]);
}

struct Packet { double t; int mode; uint8_t b[CLK_PKT_LEN]; };

static std::vector<Packet> packets()
{
    std::vector<Packet> out;
    std::vector<SpiByte> s = stream;
    s.insert(s.end(), pending.begin(), pending.end());          // bytes after the last strobe
    for (size_t i = 0; i + CLK_PKT_LEN <= s.size(); i++)
    {
        if (s[i].v != 0xA5 || s[i + 1].v != 0x5A || s[i + 2].v != 0xC3 || s[i + 3].v != 0x3C)
            continue;
        Packet p;
        p.t = s[i].t;
        p.mode = s[i].mode;
        uint8_t sum = 0;
        for (int k = 0; k < CLK_PKT_LEN; k++) { p.b[k] = s[i + k].v; if (k >= 4) sum = (uint8_t)(sum + p.b[k]); }
        check(sum == 0, "packet checksum at t=%.2f", p.t);
        out.push_back(p);
        i += CLK_PKT_LEN - 1;
    }
    return out;
}

static void print_packet(const Packet &p)
{
    const uint8_t *b = p.b;
    printf("  t=%6.2f MODE=%d flags=%c%c%c%c %02d:%02d:%02d 20%02d-%02d-%02d wd=%d lead=%d mdays=%d pdays=%d seq=%d\n",
           p.t, p.mode, b[4] & 1 ? 'R' : '-', b[4] & 2 ? 'W' : '-', b[4] & 4 ? 'H' : '-', b[4] & 8 ? 'M' : '-',
           b[5], b[6], b[7], b[10], b[9], b[8], b[11], b[12], b[13], b[14], b[15]);
}

static void bus_report()
{
    check(bus.timing_errors == 0, "I2C timing within 100 kHz limits (%d violations, %d STARTs)", bus.timing_errors, bus.starts);
    check(bus.contention == 0, "no SDA contention");
    check(bad_pixels == 0 && short_strobes == 0, "pixel interface clean (%ld pixels, %ld bad, %ld short)",
          pixels, bad_pixels, short_strobes);
}

// ---- scenarios -----------------------------------------------------------------------
static void scenario_fresh()
{
    printf("fresh: new DS3231 (oscillator-stop flag set)\n");
    boot();
    run_ms(500);
    shot("setup_lost");
    rtc_line("before");
    for (int i = 0; i < 9; i++) press(ENTER);        // HOUR .. SCREEN -> EXIT (Save)
    run_ms(1500);
    press(ENTER);                                    // save
    run_ms(300);
    rtc_line("after ");
    check((ds.reg[0x0F] & 0x80) == 0, "oscillator-stop flag cleared");
    check(ds.reg[0x0B] == 0xC8 && ds.reg[0x0D] == (uint8_t)~ds.reg[0x0C], "settings stored in alarm 2 registers");
    check(ds.reg[0x0C] == 0x06, "defaults: 12-hour, Monday first, 4:3 (bits=%02X)", ds.reg[0x0C]);
    check(ds.time_writes == 7, "time written once (%d register writes)", ds.time_writes);
    check(ds.year >= 25, "RTC now holds the firmware build time");
    run_ms(2600);
    shot("run_12h");
    bus_report();
}

static void scenario_edit()
{
    printf("edit: change every field and save\n");
    ds.set(27, 1, 31, 8, 38, 0, false);
    boot();
    run_ms(1500);
    press(ENTER);                                    // setup, HOUR selected
    shot("setup");
    press(UP); press(UP); press(UP);                 // 08 -> 11
    press(ENTER);                                    // MINUTE
    btn[DOWN] = true; run_ms(3000); btn[DOWN] = false; run_ms(120);
    press(ENTER);                                    // SECOND
    press(DOWN);
    press(ENTER);                                    // YEAR
    press(UP);                                       // 2027 -> 2028 (leap)
    press(ENTER);                                    // MONTH
    press(UP);                                       // Jan -> Feb, day 31 clamps to 29
    press(ENTER);                                    // DAY
    shot("setup_date");
    press(UP);                                       // 29 -> 1 (wraps)
    press(ENTER); press(UP);                         // FORMAT -> 24-hour
    press(ENTER); press(UP);                         // WEEK   -> Sunday
    press(ENTER); press(UP);                         // SCREEN -> 16:9
    press(ENTER);                                    // EXIT (Save)
    shot("setup_exit");
    press(ENTER);
    run_ms(200);
    rtc_line("saved ");
    printf("  minute after holding DOWN for 3 s: %02d (from 38)\n", ds.min);
    check(ds.year == 28 && ds.month == 2 && ds.day == 1, "date 2028-02-01 (month change clamped 31 -> 29, then wrapped)");
    check(ds.hour == 11, "hour 11");
    check(ds.reg[0x0C] == 0x01, "settings: wide, Sunday first, 24-hour (bits=%02X)", ds.reg[0x0C]);
    check(ds.dow == Cal_Weekday(28, 2, 1) + 1, "day-of-week register matches the date");
    run_ms(1800);
    shot("run_24h");
    bus_report();
}

static void scenario_cancel()
{
    printf("cancel: edit, then choose Cancel\n");
    ds.set(26, 12, 5, 8, 38, 0, false);
    boot();
    run_ms(1200);
    press(ENTER);
    press(UP); press(UP);                            // hour +2 (not saved)
    for (int i = 0; i < 9; i++) press(ENTER);        // -> EXIT
    press(DOWN);                                     // Save -> Cancel
    shot("setup_cancel");
    press(ENTER);
    run_ms(500);
    rtc_line("after ");
    check(ds.hour == 8 && ds.time_writes == 0, "RTC untouched (%d time writes)", ds.time_writes);
    check(ds.reg[0x0B] != 0xC8, "settings untouched");
    bus_report();
}

static void scenario_timeout()
{
    printf("timeout: no key for 60 s in setup\n");
    ds.set(26, 12, 5, 23, 59, 39, false);
    boot();
    run_ms(1000);
    press(ENTER);
    press(UP);
    run_ms(61000);
    rtc_line("after ");
    check(ds.time_writes == 0 && ds.day == 6 && ds.hour == 0, "left setup unsaved; RTC rolled over midnight by itself");
    bus_report();
}

static void scenario_nortc()
{
    printf("nortc: DS3231 missing, connected after 3 s\n");
    ds.present = false;
    boot();
    run_ms(3000);
    shot("no_rtc");
    ds.present = true;
    ds.set(26, 12, 5, 8, 38, 2, false);
    run_ms(1500);
    rtc_line("found ");
    check(pixels > 0, "screen drawn");
    bus_report();
}

static void scenario_stuck()
{
    printf("stuck: DS3231 holds SDA low mid-read at power-up\n");
    ds.set(26, 12, 5, 8, 38, 2, false);
    ds.mode = Ds3231::READ;                          // PIC reset in the middle of a read
    ds.cur = 0x00;
    ds.bit = 3;
    ds.sda_low = true;
    boot();
    check(ds.mode == Ds3231::IDLE && !ds.sda_low && bus.starts >= 1, "bus recovered at start-up (SDA released)");
    run_ms(1500);
    check(ds.time_writes == 0 && ds.min == 38, "clock running normally afterwards");
    bus_report();
}

static void scenario_fpga()
{
    printf("fpga: CLOCK_FPGA_RENDER = 1 (packets + MODE_VGA)\n");
    ds.set(12, 11, 11, 8, 38, 0, false);             // the screenshot: Sunday 11 November 2012
    boot();
    run_ms(2200);
    press(ENTER);                                    // setup
    run_ms(500);
    for (int i = 0; i < 7; i++) press(ENTER);        // -> WEEK
    press(UP);                                       // Sunday
    press(ENTER); press(UP);                         // 16:9
    press(ENTER); press(ENTER);                      // EXIT, save
    run_ms(2500);

    std::vector<Packet> pk = packets();
    for (const Packet &p : pk) print_packet(p);
    printf("  MODE_VGA changes:");
    for (const ModeEvent &m : mode_log) printf(" t=%.2f->%d", m.t, m.level);
    printf("\n");
    check(pk.size() >= 6, "%zu packets", pk.size());
    check(pk.size() && (pk[0].b[4] & CLK_PKT_FLAG_MONDAY) && pk[0].b[12] == 3 && pk[0].b[13] == 30 &&
          pk[0].b[14] == 31 && pk[0].b[11] == 0,
          "Nov 2012, Monday first (default): lead 3 (29 30 31), 30 days, prev 31, the 11th is a Sunday");
    bool idle_seen = false, wide_after = false, all_640 = true;
    for (const Packet &p : pk)
    {
        if (!(p.b[4] & CLK_PKT_FLAG_RUN)) idle_seen = true;
        if (idle_seen && (p.b[4] & CLK_PKT_FLAG_RUN))
            wide_after = (p.b[4] & CLK_PKT_FLAG_WIDE) && !(p.b[4] & CLK_PKT_FLAG_MONDAY) && p.b[12] == 4;
        all_640 = all_640 && p.mode == 1;
    }
    check(all_640, "every packet sent while MODE_VGA selects 640x480");
    check(idle_seen, "RUN=0 packet before switching to the setup screen");
    check(wide_after, "after saving: WIDE, Sunday first, lead 4 (28 29 30 31)");
    bus_report();
}

static void scenario_migrate()
{
    printf("migrate: options saved by the first build (Sunday default)\n");
    ds.set(12, 11, 11, 8, 38, 0, false);
    ds.reg[0x0B] = 0xC7; ds.reg[0x0C] = 0x01; ds.reg[0x0D] = 0xFE;    // 16:9, 24-hour, Sunday
    boot();
    run_ms(2200);
    std::vector<Packet> pk = packets();
    for (const Packet &p : pk) print_packet(p);
    check(pk.size() >= 2, "%zu packets", pk.size());
    check(pk.size() && (pk[0].b[4] & 0x0F) == (CLK_PKT_FLAG_RUN | CLK_PKT_FLAG_WIDE | CLK_PKT_FLAG_MONDAY) &&
          pk[0].b[12] == 3, "16:9 and 24-hour kept, week now Monday first (lead 3)");
    bus_report();
}

int main(int argc, char **argv)
{
    std::string s = argc > 1 ? argv[1] : "fresh";
    if (argc > 2) outdir = argv[2];
    if      (s == "fresh")   scenario_fresh();
    else if (s == "edit")    scenario_edit();
    else if (s == "cancel")  scenario_cancel();
    else if (s == "timeout") scenario_timeout();
    else if (s == "nortc")   scenario_nortc();
    else if (s == "stuck")   scenario_stuck();
    else if (s == "fpga")    scenario_fpga();
    else if (s == "migrate") scenario_migrate();
    else { printf("unknown scenario %s\n", s.c_str()); return 2; }
    printf("%s: %s\n\n", s.c_str(), failures ? "FAILED" : "passed");
    return failures ? 1 : 0;
}
