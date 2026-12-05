# WIN7_CLOCK - Windows 7 style clock, PIC32MZ side

PIC32MZ2048EFH144 program for the FPGA VGA board with a DS3231 real-time clock:

1. reads the DS3231 over soft I2C (SDA RE6, SCL RE7)
2. setup mode on the FPGA's 320 x 240, 16-bit (RGB565) screen: ENTER, then UP/DOWN
3. run mode: a text clock on the 320 x 240 screen for now; with `CLOCK_FPGA_RENDER = 1`,
   one time packet per second to the FPGA clock module, which draws the clock at 640 x 480

| Setup (ENTER) | Run screen until the FPGA clock module exists |
|---|---|
| ![setup](screen_setup.png) | ![run](screen_run.png) |

## Opening the project

MPLAB X v6.35, XC32 v6.00, PIC32MZ-EF_DFP 1.6.179 (the same tools as VGA_FONT_DEMO).
Open `WIN7_CLOCK.X` with *File > Open Project*. MPLAB X creates the `nbproject/Makefile-*.mk`
build files the first time you build.

## Wiring

| Signal | Pin | Notes |
|---|---|---|
| DS3231 SDA | RE6, pin 4 | 4.7 kOhm pull-up to **3.3 V** |
| DS3231 SCL | RE7, pin 5 | 4.7 kOhm pull-up to **3.3 V** |
| DS3231 VCC | 3.3 V | RE6/RE7 are analog pins (AN16/AN15), not 5 V tolerant |
| UP / DOWN | RA2 / RA3 | high when pressed (switch to 3.3 V); internal pull-downs on |
| ENTER | RA4 | low when pressed (switch to GND); internal pull-up on |
| SPI1, MEMWR, MODE_VGA, DREQ | as in VGA_FONT_DEMO | pin map in `board.h` |

Most DS3231 modules already carry the 4.7 kOhm pull-ups; power the module from 3.3 V, or they
pull RE6/RE7 to 5 V.

## Using it

**Run mode** - the DS3231 is read every 20 ms and the screen is updated on each new second.
ENTER opens setup.

**Setup mode** - ENTER moves to the next field, UP/DOWN change the selected one (held: repeat
after 0.45 s, fast after 2 s).

| Field | Range |
|---|---|
| Time | hour 0-23, minute, second |
| Date | year 2000-2099, month, day (clamped to the month length) |
| Day | shown only, from the date |
| Clock | 12-hour (`8:38:02 AM`, as on Windows 7) / 24-hour |
| Week starts | Monday / Sunday (as on a US Windows 7) |
| Monitor | 4:3 / 16:9 |
| Exit | Save / Cancel; ENTER confirms |

- The edited time keeps running while you set the other fields. Changing the seconds restarts
  that second, so set it when your reference clock ticks.
- Save writes the RTC on the edited clock's next second boundary (writing the DS3231 seconds
  register restarts its countdown). If only the options changed, the RTC time is not written.
- No key for 60 s leaves setup without saving.
- If the DS3231 lost its time (oscillator-stop flag, e.g. a flat battery), the program starts in
  setup with the firmware build time filled in.
- The three options are kept in the DS3231's unused alarm 2 registers (0x0B-0x0D), so the
  battery keeps them. Alarm interrupts stay off. Options saved by the first build keep their
  clock format and monitor; their week start becomes Monday.
- If the DS3231 does not answer, an error screen names the pins and the program retries every
  second. A DS3231 left holding SDA low by a PIC reset is clocked free at start-up.

## Files

| File | Contents |
|---|---|
| `main.c` | start-up and the main loop |
| `config_bits.c` | configuration bits: 200 MHz from the 24 MHz external oscillator |
| `system.c/h` | clock frequencies, flash wait states |
| `delay.c/h` | core-timer delays and `Delay_GetMs()` |
| `board.c/h` | pin map, pin directions, pull-ups, PPS |
| `spi.c/h` | SPI1 (FPGA link) and SPI2 drivers |
| `fpga_vga.c/h` | pixel writes to the FPGA frame buffer |
| `colors.h` | RGB565 colours and the `RGB565(r, g, b)` macro |
| `clock_app.c/h` | run, setup and error screens and their state machine |
| `clock_link.c/h` | MODE_VGA and the time packet for the FPGA (format in the header) |
| `clock_config.h` | clock options |
| `ds3231.c/h` | RTC time, oscillator-stop flag, settings in alarm 2 |
| `soft_i2c.c/h` | bit-banged I2C, ~100 kHz, with bus recovery |
| `buttons.c/h` | debounce and auto-repeat |
| `clk_gfx.c/h` | fills, gradients and anti-aliased text through `VGA_WritePixel()` |
| `clk_calendar.c/h` | days per month, weekday, second increment |
| `clk_font.h`, `clk_font_*.c` | 4 bpp anti-aliased Open Sans fonts, ~26 KB (`FONT_LICENSE.txt`) |
| `tools/make_font.py`, `tools/make_fonts.sh` | font table generator (Python 3 + Pillow) |
| `sim/` | PC simulation, see below |

## Settings to check on the board

| Setting | Where | Default |
|---|---|---|
| `CLOCK_FPGA_RENDER` | `clock_config.h` | 0 = PIC text clock; 1 = FPGA draws the clock at 640 x 480 |
| `BUTTON1_PRESSED()` ... `BUTTON3_PRESSED()` | `board.h` | UP/DOWN pressed = 1, ENTER pressed = 0 (pulls set in `Board_Init()`) |
| `HALF_BIT_US` | `soft_i2c.c` | 5 us, ~100 kHz I2C |
| `VGA_SPI_CLOCK_HZ`, `VGA_STROBE_NS` | `fpga_vga.h` | 50 MHz, 100 ns - as in VGA_FONT_DEMO |

## Changes from VGA_FONT_DEMO

- **Clock source.** The 24 MHz external oscillator (EC mode on OSC1) feeds the PLL instead of
  the internal FRC: 24 MHz / 3 x 50 / 2 = 200 MHz, so SYSCLK and every timing stay the same.
- **No LED.** RE4 is no longer driven.
- **Pins.** `board.c/h` add the DS3231 lines (open drain through TRIS, LAT kept 0) and the
  button pulls (UP/DOWN pull-downs, ENTER pull-up); DREQ is used for the FPGA packets.
- **Delays.** `Delay_GetMs()` added: a millisecond clock that survives the 42.9 s core-timer
  wrap if called at least every 40 s.
- The font demo modules (`fonts`, `graphics`, `counter`, `demo`) are not part of this program.

## FPGA link (stage 2)

With `CLOCK_FPGA_RENDER = 1`, run mode sets MODE_VGA high (640 x 480) and sends one 17-byte
packet as SPI1 stream bytes (no MEMWR) within 20 ms of each new RTC second, once DREQ is high.
If DREQ stays low for 20 ms the packet is dropped; the next one follows a second later.
Entering setup sends a packet with RUN = 0, waits 50 ms, then sets MODE_VGA low and draws the
setup screen. Leaving setup sets MODE_VGA high and sends a RUN = 1 packet at once.

| Byte | Field | Value |
|---|---|---|
| 0-3 | sync | `A5 5A C3 3C` |
| 4 | flags | bit0 RUN (1 = draw, 0 = stop writing the frame buffer), bit1 WIDE (16:9), bit2 H12, bit3 MONDAY |
| 5-7 | hour, minute, second | 0-23, 0-59, 0-59 |
| 8-10 | day, month, year | 1-31, 1-12, 0-99 = 2000-2099 |
| 11 | weekday | 0-6, 0 = Sunday |
| 12 | lead | previous-month days before day 1 in the 6 x 7 grid (1-7) |
| 13 | mdays | days in this month |
| 14 | pdays | days in the previous month |
| 15 | seq | packet counter |
| 16 | check | bytes 4-16 sum to 0 (mod 256) |

- Hunt for the sync bytes, take the next 13, accept them only if the checksum is zero, then
  latch all fields at once. The setup screen's pixel bytes also pass through `spi_input_mpeg`;
  sync and checksum reject them (or gate the parser with MODE_VGA).
- Calendar, 42 cells: cell *i* < lead shows `pdays - lead + 1 + i` (grey), then 1..mdays, then
  the next month from 1 (grey); today is cell `lead + day - 1`. The PIC already applies the week
  start. Example from the Windows 7 screenshot, 11 Nov 2012: lead 4 (28 29 30 31), mdays 30,
  pdays 31.
- WIDE: a 16:9 monitor that stretches 640 x 480 to full width widens it by 4/3, so draw with x
  scaled by 3/4 about the centre to keep the dial round. Choose 4:3 if the monitor pillarboxes.

## PC simulation

`sim/run_sim.sh` (needs g++) builds every source except `main.c` as C++ against `sim/xc.h`, in
both `CLOCK_FPGA_RENDER` modes, and runs the scenarios below. The FPGA model rebuilds pixels
the way the board does (5 SPI1 bytes, then MEMWR) and treats all other bytes as stream data;
the DS3231 model works at bit level and every I2C edge is checked against the 100 kHz limits.
Screenshots go to `sim/out/` (PPM).

| Scenario | Checks |
|---|---|
| fresh | flat-battery RTC: setup with the build time, saved, oscillator-stop flag cleared |
| edit | every field, auto-repeat, 31 Jan -> Feb clamps to 29 (2028), save |
| cancel | Cancel leaves time and settings untouched |
| timeout | 60 s without a key leaves setup unsaved |
| nortc | error screen, recovers when the DS3231 appears |
| stuck | a DS3231 holding SDA low at power-up is clocked free |
| fpga | packet bytes and checksum, RUN = 0 before MODE_VGA goes low, flags after saving |
