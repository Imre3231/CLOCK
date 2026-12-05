/*******************************************************************************
 * clock_app.c - Windows 7 style clock: run mode and button-driven setup
 *
 * Run:    the DS3231 is read every CLK_RTC_POLL_MS; on each new second the
 *         FPGA gets a time packet (CLOCK_FPGA_RENDER = 1) or the PIC redraws
 *         its 320 x 240 text clock. ENTER opens setup.
 * Setup:  ENTER steps through the fields, UP/DOWN change the selected one.
 *         The edited time keeps running, so it is still exact when saved.
 * No RTC: error screen, retried every second.
 ******************************************************************************/

#include "colors.h"
#include "delay.h"
#include "fpga_vga.h"
#include "clock_config.h"
#include "clock_types.h"
#include "clk_calendar.h"
#include "clk_font.h"
#include "clk_gfx.h"
#include "buttons.h"
#include "ds3231.h"
#include "soft_i2c.h"
#include "clock_link.h"
#include "clock_app.h"

/* Colours: Windows 7 look */
#define COL_BG          RGB565(0xF4, 0xF7, 0xFC)
#define COL_TITLE_TOP   RGB565(0x6A, 0x9C, 0xDA)
#define COL_TITLE_BOT   RGB565(0x2D, 0x62, 0xAC)
#define COL_TITLE_FG    RGB565(0xFF, 0xFF, 0xFF)
#define COL_LABEL       RGB565(0x4C, 0x4C, 0x4C)
#define COL_VALUE       RGB565(0x10, 0x10, 0x10)
#define COL_DIM         RGB565(0x8C, 0x8C, 0x8C)
#define COL_SEL_BG      RGB565(0xDC, 0xEB, 0xFC)
#define COL_SEL_EDGE    RGB565(0x5B, 0x96, 0xDC)
#define COL_LINE        RGB565(0xD2, 0xDB, 0xE8)
#define COL_HINT        RGB565(0x6E, 0x6E, 0x6E)
#define COL_WARN        RGB565(0xC4, 0x1E, 0x1E)

/* Layout, 320 x 240 */
#define TITLE_H         28
#define TITLE_X         12
#define NOTE_Y          31          /* warning line under the title */
#define ROW_TOP         47
#define ROW_PITCH       23
#define ROW_H           21
#define LABEL_X         16
#define VALUE_X         118
#define PAD             4           /* text inset inside a value box */
#define SEP_W           12          /* ':' / '-' between number boxes */
#define LINE_Y          213
#define HINT_Y          218
#define HINT_H          18
#define RUN_TIME_Y      62
#define RUN_TIME_H      52
#define RUN_DATE_Y      126
#define RUN_DATE_H      24

typedef enum { ST_BOOT, ST_RUN, ST_SETUP, ST_NO_RTC } STATE;

typedef enum
{
    F_HOUR, F_MINUTE, F_SECOND,
    F_YEAR, F_MONTH, F_DAY,
    F_FORMAT, F_WEEK, F_SCREEN, F_EXIT,
    F_COUNT
} FIELD;

enum { ROW_TIME, ROW_DATE, ROW_DAY, ROW_FORMAT, ROW_WEEK, ROW_SCREEN, ROW_EXIT, ROW_COUNT };

static const char *const row_label[ROW_COUNT] =
{
    "Time", "Date", "Day", "Clock", "Week starts", "Monitor", "Exit"
};

static const uint8_t field_row[F_COUNT] =
{
    ROW_TIME, ROW_TIME, ROW_TIME, ROW_DATE, ROW_DATE, ROW_DATE,
    ROW_FORMAT, ROW_WEEK, ROW_SCREEN, ROW_EXIT
};

/* Two-state fields, text for false / true */
static const char *const toggle_text[4][2] =
{
    { "24-hour", "12-hour" },       /* F_FORMAT: hour12 */
    { "Sunday",  "Monday"  },       /* F_WEEK:   monday */
    { "4:3",     "16:9"    },       /* F_SCREEN: wide   */
    { "Cancel",  "Save"    },       /* F_EXIT:   save   */
};

typedef struct { int x, y, w; } BOX;

static STATE        state = ST_BOOT;
static CLK_SETTINGS settings;
static CLK_DATETIME shown;              /* last time read from the RTC */
static uint32_t     shown_ms;           /* when its second started */
static uint32_t     poll_ms;
static uint8_t      rtc_errors;
static bool         refresh;            /* redraw / resend on the next poll */

static CLK_DATETIME edit;               /* setup copy, keeps running */
static uint32_t     edit_ms;            /* start of its current second */
static CLK_SETTINGS edit_set;
static bool         edit_save;
static bool         time_changed;
static FIELD        field;
static uint32_t     key_ms;

static void setup_enter(uint32_t now, bool lost);
static void error_enter(uint32_t now);

/* ---------------------------------------------------------------------------
 * Helpers
 * ------------------------------------------------------------------------- */

static char *put2(char *p, uint8_t v)
{
    p[0] = (char)('0' + v / 10u);
    p[1] = (char)('0' + v % 10u);
    p[2] = '\0';
    return p + 2;
}

static bool same_time(const CLK_DATETIME *a, const CLK_DATETIME *b)
{
    return a->second == b->second && a->minute == b->minute && a->hour == b->hour &&
           a->day == b->day && a->month == b->month && a->year == b->year;
}

static uint8_t step(uint8_t v, int dir, uint8_t lo, uint8_t hi)
{
    if (dir > 0)
    {
        return v >= hi ? lo : (uint8_t)(v + 1u);
    }
    return v <= lo ? hi : (uint8_t)(v - 1u);
}

/* Firmware build time: a sensible start when the RTC has lost its time */
static CLK_DATETIME build_time(void)
{
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char       *d = __DATE__;     /* "Dec  5 2026" */
    const char       *t = __TIME__;     /* "00:12:34" */
    CLK_DATETIME      b;
    uint8_t           m;

    b.month = 1;
    for (m = 0; m < 12u; m++)
    {
        if (d[0] == months[3 * m] && d[1] == months[3 * m + 1] && d[2] == months[3 * m + 2])
        {
            b.month = (uint8_t)(m + 1u);
        }
    }
    b.day    = (uint8_t)((d[4] == ' ' ? 0 : d[4] - '0') * 10 + d[5] - '0');
    b.year   = (uint8_t)((d[9] - '0') * 10 + d[10] - '0');
    b.hour   = (uint8_t)((t[0] - '0') * 10 + t[1] - '0');
    b.minute = (uint8_t)((t[3] - '0') * 10 + t[4] - '0');
    b.second = (uint8_t)((t[6] - '0') * 10 + t[7] - '0');
    return b;
}

static void draw_title(const char *title)
{
    ClkGfx_FillGradient(0, 0, TITLE_X, TITLE_H, COL_TITLE_TOP, COL_TITLE_BOT);
    ClkGfx_TextOnGradient(TITLE_X, 0, VGA_WIDTH - TITLE_X, TITLE_H, &clk_font_bold, title,
                          COL_TITLE_FG, COL_TITLE_TOP, COL_TITLE_BOT, CLK_ALIGN_LEFT);
}

static void draw_hint(const char *hint)
{
    ClkGfx_Text(0, HINT_Y, VGA_WIDTH, HINT_H, &clk_font_small, hint, COL_HINT, COL_BG,
                CLK_ALIGN_CENTER);
}

/* ---------------------------------------------------------------------------
 * Run screen: the PIC's text clock (CLOCK_FPGA_RENDER = 0)
 * ------------------------------------------------------------------------- */
#if !CLOCK_FPGA_RENDER

static char *append(char *p, const char *s)
{
    while (*s)
    {
        *p++ = *s++;
    }
    *p = '\0';
    return p;
}

static void run_draw_static(void)
{
    ClkGfx_Fill(0, 0, VGA_WIDTH, VGA_HEIGHT, COL_BG);
    draw_hint("ENTER: setup");
}

static void run_draw_time(const CLK_DATETIME *t, bool date_too)
{
    char  buf[40];
    char *p = buf;

    if (settings.hour12)
    {
        uint8_t h = (uint8_t)(t->hour % 12u ? t->hour % 12u : 12u);

        if (h >= 10u)
        {
            *p++ = '1';
        }
        *p++ = (char)('0' + h % 10u);
    }
    else
    {
        p = put2(p, t->hour);
    }
    *p++ = ':';
    p = put2(p, t->minute);
    *p++ = ':';
    put2(p, t->second);

    if (!settings.hour12)
    {
        ClkGfx_Text(0, RUN_TIME_Y, VGA_WIDTH, RUN_TIME_H, &clk_font_large, buf,
                    COL_VALUE, COL_BG, CLK_ALIGN_CENTER);
    }
    else
    {
        /* " AM" in the 17 px font, on the baseline of the large digits */
        const char *ampm  = t->hour < 12u ? " AM" : " PM";
        int         tw    = ClkGfx_TextWidth(&clk_font_large, buf);
        int         split = (VGA_WIDTH - tw - ClkGfx_TextWidth(&clk_font_bold, ampm)) / 2 + tw;
        int         ay    = RUN_TIME_Y + (RUN_TIME_H - clk_font_large.height) / 2 +
                            clk_font_large.baseline - clk_font_bold.baseline;
        int         ah    = clk_font_bold.height;

        ClkGfx_Text(0, RUN_TIME_Y, split, RUN_TIME_H, &clk_font_large, buf,
                    COL_VALUE, COL_BG, CLK_ALIGN_RIGHT);
        ClkGfx_Fill(split, RUN_TIME_Y, VGA_WIDTH - split, ay - RUN_TIME_Y, COL_BG);
        ClkGfx_Text(split, ay, VGA_WIDTH - split, ah, &clk_font_bold, ampm,
                    COL_VALUE, COL_BG, CLK_ALIGN_LEFT);
        ClkGfx_Fill(split, ay + ah, VGA_WIDTH - split, RUN_TIME_Y + RUN_TIME_H - ay - ah, COL_BG);
    }

    if (date_too)                       /* "Saturday, 5 December 2026" */
    {
        p = append(buf, Cal_WeekdayName(Cal_Weekday(t->year, t->month, t->day)));
        p = append(p, ", ");
        if (t->day >= 10u)
        {
            *p++ = (char)('0' + t->day / 10u);
        }
        *p++ = (char)('0' + t->day % 10u);
        *p++ = ' ';
        p = append(p, Cal_MonthName(t->month));
        p = append(p, " 20");
        put2(p, t->year);
        ClkGfx_Text(0, RUN_DATE_Y, VGA_WIDTH, RUN_DATE_H, &clk_font_medium, buf,
                    COL_LABEL, COL_BG, CLK_ALIGN_CENTER);
    }
}

#endif

/* ---------------------------------------------------------------------------
 * Run mode
 * ------------------------------------------------------------------------- */

static void run_enter(uint32_t now)
{
    state   = ST_RUN;
    refresh = true;
    poll_ms = now - CLK_RTC_POLL_MS;    /* poll right away */
#if CLOCK_FPGA_RENDER
    ClkLink_Screen(CLK_SCREEN_640);
#else
    run_draw_static();
#endif
}

static void run_task(uint32_t now, BTN_EVENT ev)
{
    CLK_DATETIME t;
    bool         new_date;

    if (ev == BTN_ENTER)
    {
        setup_enter(now, false);
        return;
    }
    if (now - poll_ms < CLK_RTC_POLL_MS)
    {
        return;
    }
    poll_ms = now;

    if (!DS3231_ReadTime(&t))
    {
        if (++rtc_errors >= 3u)
        {
            error_enter(now);
        }
        return;
    }
    rtc_errors = 0;
    if (!refresh && same_time(&t, &shown))
    {
        return;
    }
    new_date = refresh || t.day != shown.day || t.month != shown.month || t.year != shown.year;
    if (t.second != shown.second)
    {
        shown_ms = now;                 /* a new second just started */
    }
    shown   = t;
    refresh = false;
#if CLOCK_FPGA_RENDER
    (void)new_date;
    ClkLink_Send(&shown, &settings, true);
#else
    run_draw_time(&shown, new_date);
#endif
}

#if CLOCK_FPGA_RENDER
/* Stops the FPGA clock and brings up the PIC's 320 x 240 screen */
static void fpga_stop(void)
{
    if (state == ST_RUN)
    {
        ClkLink_Send(&shown, &settings, false);
        Delay_ms(CLK_FPGA_STOP_MS);         /* let it finish the frame it is drawing */
    }
    ClkLink_Screen(CLK_SCREEN_320);
}
#endif

/* ---------------------------------------------------------------------------
 * Setup mode
 * ------------------------------------------------------------------------- */

static bool *toggle_of(FIELD f)
{
    switch (f)
    {
    case F_FORMAT: return &edit_set.hour12;
    case F_WEEK:   return &edit_set.monday;
    case F_SCREEN: return &edit_set.wide;
    default:       return &edit_save;
    }
}

static BOX field_box(FIELD f)
{
    int d  = ClkGfx_TextWidth(&clk_font_bold, "0");
    int w2 = 2 * d + 2 * PAD;
    int w4 = 4 * d + 2 * PAD;
    BOX b;

    b.x = VALUE_X;
    b.y = ROW_TOP + field_row[f] * ROW_PITCH;
    b.w = w2;
    switch (f)
    {
    case F_HOUR:                                    break;
    case F_MINUTE: b.x += w2 + SEP_W;               break;
    case F_SECOND: b.x += 2 * (w2 + SEP_W);         break;
    case F_YEAR:   b.w  = w4;                       break;
    case F_MONTH:  b.x += w4 + SEP_W;               break;
    case F_DAY:    b.x += w4 + w2 + 2 * SEP_W;      break;
    default:
    {
        int a = ClkGfx_TextWidth(&clk_font_bold, toggle_text[f - F_FORMAT][0]);
        int c = ClkGfx_TextWidth(&clk_font_bold, toggle_text[f - F_FORMAT][1]);

        b.w = (a > c ? a : c) + 2 * PAD;
        break;
    }
    }
    return b;
}

static const char *field_text(FIELD f, char *buf)
{
    switch (f)
    {
    case F_HOUR:   put2(buf, edit.hour);               break;
    case F_MINUTE: put2(buf, edit.minute);             break;
    case F_SECOND: put2(buf, edit.second);             break;
    case F_YEAR:   put2(put2(buf, 20), edit.year);     break;
    case F_MONTH:  put2(buf, edit.month);              break;
    case F_DAY:    put2(buf, edit.day);                break;
    default:       return toggle_text[f - F_FORMAT][*toggle_of(f) ? 1 : 0];
    }
    return buf;
}

/* Value box; the selected one gets the Windows 7 highlight frame */
static void draw_field(FIELD f)
{
    char        buf[6];
    const char *s  = field_text(f, buf);
    BOX         b  = field_box(f);
    int         e  = f == field ? 1 : 0;            /* frame width */
    uint16_t    bg = e ? COL_SEL_BG : COL_BG;

    if (e)
    {
        ClkGfx_Frame(b.x, b.y, b.w, ROW_H, COL_SEL_EDGE);
    }
    ClkGfx_Fill(b.x + e, b.y + e, PAD - e, ROW_H - 2 * e, bg);
    ClkGfx_Text(b.x + PAD, b.y + e, b.w - PAD - e, ROW_H - 2 * e, &clk_font_bold, s,
                COL_VALUE, bg, CLK_ALIGN_LEFT);
}

static void draw_row(uint8_t row)
{
    FIELD f;

    if (row == ROW_DAY)
    {
        ClkGfx_Text(VALUE_X + PAD, ROW_TOP + ROW_DAY * ROW_PITCH, 150, ROW_H, &clk_font_bold,
                    Cal_WeekdayName(Cal_Weekday(edit.year, edit.month, edit.day)),
                    COL_DIM, COL_BG, CLK_ALIGN_LEFT);
        return;
    }
    for (f = F_HOUR; f < F_COUNT; f = (FIELD)(f + 1))
    {
        if (field_row[f] == row)
        {
            draw_field(f);
        }
    }
}

static void draw_separators(FIELD first, const char *sep)
{
    FIELD f;

    for (f = first; f < (FIELD)(first + 2); f = (FIELD)(f + 1))
    {
        BOX b = field_box(f);

        ClkGfx_Text(b.x + b.w, b.y, SEP_W, ROW_H, &clk_font_bold, sep, COL_DIM, COL_BG,
                    CLK_ALIGN_CENTER);
    }
}

static void setup_draw_all(bool lost)
{
    uint8_t row;

    draw_title("Clock setup");
    ClkGfx_Fill(0, TITLE_H, VGA_WIDTH, VGA_HEIGHT - TITLE_H, COL_BG);
    if (lost)
    {
        ClkGfx_Text(LABEL_X, NOTE_Y, VGA_WIDTH - LABEL_X, 14, &clk_font_small,
                    "The clock lost its time - please set it", COL_WARN, COL_BG, CLK_ALIGN_LEFT);
    }
    for (row = 0; row < ROW_COUNT; row++)
    {
        ClkGfx_Text(LABEL_X, ROW_TOP + row * ROW_PITCH, VALUE_X - LABEL_X - 4, ROW_H,
                    &clk_font_medium, row_label[row], COL_LABEL, COL_BG, CLK_ALIGN_LEFT);
        draw_row(row);
    }
    draw_separators(F_HOUR, ":");
    draw_separators(F_YEAR, "-");
    ClkGfx_Fill(10, LINE_Y, VGA_WIDTH - 20, 1, COL_LINE);
    draw_hint("UP / DOWN: change        ENTER: next");
}

static void setup_enter(uint32_t now, bool lost)
{
#if CLOCK_FPGA_RENDER
    fpga_stop();
#endif
    state        = ST_SETUP;
    edit         = lost ? build_time() : shown;
    edit_ms      = lost ? now : shown_ms;
    edit_set     = settings;
    edit_save    = true;
    time_changed = lost;
    field        = F_HOUR;
    key_ms       = now;
    setup_draw_all(lost);
}

static void setup_leave(uint32_t now, bool save)
{
    if (save)
    {
        bool ok = true;

        if (time_changed)
        {
            /* Writing the seconds restarts the DS3231 countdown, so write on
             * the edited clock's next second boundary to keep its phase. */
            draw_hint("Saving...");
            while (Delay_GetMs() - edit_ms < 1000u)
            {
            }
            Cal_AddSecond(&edit);
            ok  = DS3231_SetTime(&edit);
            now = Delay_GetMs();
        }
        ok = ok && DS3231_SaveSettings(&edit_set);
        settings = edit_set;
        if (!ok)
        {
            error_enter(now);
            return;
        }
    }
    run_enter(now);
}

static void change_field(int dir, uint32_t now)
{
    switch (field)
    {
    case F_HOUR:   edit.hour   = step(edit.hour, dir, 0, 23);   break;
    case F_MINUTE: edit.minute = step(edit.minute, dir, 0, 59); break;
    case F_SECOND: edit.second = step(edit.second, dir, 0, 59);
                   edit_ms = now;                   /* the new second starts now */
                   break;
    case F_YEAR:   edit.year   = step(edit.year, dir, 0, 99);   break;
    case F_MONTH:  edit.month  = step(edit.month, dir, 1, 12);  break;
    case F_DAY:    edit.day    = step(edit.day, dir, 1, Cal_DaysInMonth(edit.year, edit.month));
                   break;
    default:
        *toggle_of(field) = !*toggle_of(field);
        draw_field(field);
        return;
    }
    Cal_ClampDay(&edit);
    time_changed = true;
    draw_row(field_row[field]);
    if (field_row[field] == ROW_DATE)
    {
        draw_row(ROW_DAY);
    }
}

static void setup_task(uint32_t now, BTN_EVENT ev)
{
    uint8_t day    = edit.day;
    bool    ticked = false;

    while (now - edit_ms >= 1000u)          /* the edited clock keeps running */
    {
        edit_ms += 1000u;
        Cal_AddSecond(&edit);
        ticked = true;
    }
    if (ticked)
    {
        draw_row(ROW_TIME);
        if (edit.day != day)
        {
            draw_row(ROW_DATE);
            draw_row(ROW_DAY);
        }
    }

    if (ev == BTN_NONE)
    {
        if (now - key_ms >= CLK_SETUP_TIMEOUT_MS)
        {
            setup_leave(now, false);
        }
        return;
    }
    key_ms = now;

    if (ev == BTN_ENTER)
    {
        FIELD old = field;

        if (field == F_EXIT)
        {
            setup_leave(now, edit_save);
            return;
        }
        field = (FIELD)(field + 1);
        draw_field(old);
        draw_field(field);
        if (field == F_EXIT)
        {
            draw_hint("UP / DOWN: save or cancel        ENTER: done");
        }
        return;
    }
    change_field(ev == BTN_UP ? 1 : -1, now);
}

/* ---------------------------------------------------------------------------
 * RTC missing
 * ------------------------------------------------------------------------- */

static void error_enter(uint32_t now)
{
#if CLOCK_FPGA_RENDER
    fpga_stop();
#endif
    state   = ST_NO_RTC;
    poll_ms = now;
    draw_title("Clock");
    ClkGfx_Fill(0, TITLE_H, VGA_WIDTH, VGA_HEIGHT - TITLE_H, COL_BG);
    ClkGfx_Text(0, 72, VGA_WIDTH, 24, &clk_font_bold, "DS3231 not responding",
                COL_WARN, COL_BG, CLK_ALIGN_CENTER);
    ClkGfx_Text(0, 104, VGA_WIDTH, 20, &clk_font_medium, "SDA = RE6 (pin 4)   SCL = RE7 (pin 5)",
                COL_LABEL, COL_BG, CLK_ALIGN_CENTER);
    ClkGfx_Text(0, 126, VGA_WIDTH, 20, &clk_font_medium, "Check 3.3 V supply and pull-ups",
                COL_LABEL, COL_BG, CLK_ALIGN_CENTER);
    draw_hint("Retrying every second");
}

/* Reads the RTC, then enters run mode, setup (time lost) or the error screen */
static void rtc_start(uint32_t now)
{
    bool lost = false;

    rtc_errors = 0;
    if (!DS3231_Init() || !DS3231_TimeLost(&lost) || !DS3231_LoadSettings(&settings))
    {
        if (state != ST_NO_RTC)
        {
            error_enter(now);
        }
        return;
    }
    if (lost || !DS3231_ReadTime(&shown))
    {
        setup_enter(now, true);
        return;
    }
    shown_ms = now;
    run_enter(now);
}

static void error_task(uint32_t now)
{
    if (now - poll_ms >= 1000u)
    {
        poll_ms = now;
        SoftI2C_Recover();
        rtc_start(now);
    }
}

/* ---------------------------------------------------------------------------
 * Public
 * ------------------------------------------------------------------------- */

void Clock_Init(void)
{
    SoftI2C_Recover();
    rtc_start(Delay_GetMs());
}

void Clock_Task(void)
{
    uint32_t  now = Delay_GetMs();
    BTN_EVENT ev  = Btn_Poll(now);

    switch (state)
    {
    case ST_RUN:   run_task(now, ev);   break;
    case ST_SETUP: setup_task(now, ev); break;
    default:       error_task(now);     break;
    }
}
