#include "../common.h"
#include "font.h"

#define SCRATCH     ((volatile u32*)0x0B000000)
#define RAM_SCRATCH ((volatile u32*)0x02310000)
#define FB_TOP      ((volatile u16*)0x06800000)
#define FB_BOT      ((volatile u16*)0x06200000)

#define ITERS9 1024
#define REPEATS 3

#define COL_BG     0x8000
#define COL_TEXT   0xFFFF
#define COL_TITLE  0x83FF
#define COL_HEAD   0xFFE0
#define COL_BAD    0x801F

extern char k9_begin[], k9_end[];
extern char k9_b[], k9_bx[], k9_blx[], k9_movpc[], k9_ldrpc[], k9_ldmpc[],
    k9_tbx_al[], k9_tbx_un[], k9_tbne[], k9_tbeq[], k9_nop4[], k9_ldr4[], k9_ldrne4[],
    k9_ldreq4[], k9_str4[], k9_strne4[], k9_streq4[], k9_addne4[], k9_addeq4[], k9_mixed[];
void icache_invalidate(void);

typedef void (*kfn)(u32 n, volatile u32* scratch);

// use_ram: 0 = DTCM scratch, 1 = uncached main RAM scratch
static const struct {
    const char* name;
    const char* code;
    int use_ram;
} tests9[N_TESTS9] = {
    {"B loop",        k9_b,      0},
    {"BX",            k9_bx,     0},
    {"BLX reg",       k9_blx,    0},
    {"MOV PC",        k9_movpc,  0},
    {"LDR PC",        k9_ldrpc,  0},
    {"LDM {PC}",      k9_ldmpc,  0},
    {"T BX aligned",  k9_tbx_al, 0},
    {"T BX unalign",  k9_tbx_un, 0},
    {"T BNE taken",   k9_tbne,   0},
    {"T BEQ+B",       k9_tbeq,   0},
    {"NOP x4",        k9_nop4,   1},
    {"LDR x4",        k9_ldr4,   1},
    {"LDRNE x4 run",  k9_ldrne4, 1},
    {"LDREQ x4 skip", k9_ldreq4, 1},
    {"STR x4",        k9_str4,   1},
    {"STRNE x4 run",  k9_strne4, 1},
    {"STREQ x4 skip", k9_streq4, 1},
    {"ADDNE x4 run",  k9_addne4, 1},
    {"ADDEQ x4 skip", k9_addeq4, 1},
    {"mixed cond",    k9_mixed,  1},
};

static const u32 colBase[N_COLS9] = { 0x01FF8000, 0x02300000, 0x02200000 };
static const char* const colName[N_COLS9] = { "ITCM", "RAM", "RAM+IC" };
static const char* const ops7[N_OPS7] = { "MUL", "MLA", "UMULL", "SMULL", "T.MUL" };

void* memcpy(void* d, const void* s, unsigned n)
{
    u8* dd = d;
    const u8* ss = s;
    while (n--)
        *dd++ = *ss++;
    return d;
}

void* memset(void* d, int v, unsigned n)
{
    u8* dd = d;
    while (n--)
        *dd++ = (u8)v;
    return d;
}

static void fill(volatile u16* fb, u16 c)
{
    for (u32 i = 0; i < 256 * 192; i++)
        fb[i] = c;
}

static void putc_at(volatile u16* fb, int col, int row, char ch, u16 c)
{
    if (ch < 0x20 || ch > 0x7E)
        ch = '?';
    const u8* g = font5x7[ch - 0x20];
    volatile u16* p = fb + row * 8 * 256 + col * 6;
    for (int y = 0; y < 8; y++)
    {
        for (int x = 0; x < 6; x++)
            p[y * 256 + x] = (x < 5 && (g[y] & (0x10 >> x))) ? c : COL_BG;
    }
}

static void puts_at(volatile u16* fb, int col, int row, const char* s, u16 c)
{
    while (*s && col < 42)
        putc_at(fb, col++, row, *s++, c);
}

static void puts_right(volatile u16* fb, int endcol, int row, const char* s, u16 c)
{
    int n = 0;
    while (s[n])
        n++;
    puts_at(fb, endcol - n, row, s, c);
}

static void fmt_fixed(char* buf, u32 v100)
{
    char tmp[12];
    int n = 0;
    u32 ip = udiv(v100, 100);
    u32 fp = v100 - ip * 100;

    do
    {
        u32 next = udiv(ip, 10);
        tmp[n++] = '0' + (ip - next * 10);
        ip = next;
    } while (ip);

    int o = 0;
    while (n)
        buf[o++] = tmp[--n];
    buf[o++] = '.';
    u32 tens = udiv(fp, 10);
    buf[o++] = '0' + tens;
    buf[o++] = '0' + (fp - tens * 10);
    buf[o] = 0;
}

static void fmt_hex(char* buf, u32 v, int digits)
{
    static const char hex[] = "0123456789ABCDEF";
    for (int i = 0; i < digits; i++)
        buf[i] = hex[(v >> ((digits - 1 - i) * 4)) & 0xF];
    buf[digits] = 0;
}

static u32 timed(kfn k, u32 n, volatile u32* data)
{
    REG16(TM0CNT_H) = 0;
    REG16(TM1CNT_H) = 0;
    REG16(TM0CNT_L) = 0;
    REG16(TM1CNT_L) = 0;
    REG16(TM1CNT_H) = 0x84; // cascade on TM0
    REG16(TM0CNT_H) = 0x80; // start, 33.5 MHz
    k(n, data);
    REG16(TM0CNT_H) = 0;
    return REG16(TM0CNT_L) | ((u32)REG16(TM1CNT_L) << 16);
}

// returns hundredths of an ARM9 cycle per iteration.
// T(2n) - T(n) cancels out timer and call overhead; * 2 converts 33.5 MHz timer ticks to 67 MHz ARM9 cycles.
static u32 per_iter(kfn k, u32 n, volatile u32* data)
{
    u32 a = ~0u;
    u32 b = ~0u;
    for (int i = 0; i < REPEATS; i++)
    {
        u32 t = timed(k, n, data);
        if (t < a)
            a = t;
        t = timed(k, 2 * n, data);
        if (t < b)
            b = t;
    }
    return udiv((b - a) * 2 * 100 + n / 2, n);
}

static void setup_video(void)
{
    REG16(0x04000304) = 0x8203;     // POWCNT1: both 2D engines on, top screen = engine A
    REG8(0x04000240) = 0x80;        // VRAM A -> LCDC (top direct bitmap)
    REG8(0x04000242) = 0x84;        // VRAM C -> sub BG (bottom bitmap)
    REG32(0x04000000) = 0x00020000; // DISPCNT A: VRAM display mode (VRAM A)
    REG32(0x04001000) = 0x00010805; // DISPCNT B: mode 5, BG3 enabled
    REG16(0x0400100E) = 0x4084;     // BG3CNT B: 256x256 direct 16-bit bitmap
    REG16(0x04001030) = 0x100;
    REG16(0x04001032) = 0;
    REG16(0x04001034) = 0;
    REG16(0x04001036) = 0x100;
    REG32(0x04001038) = 0;
    REG32(0x0400103C) = 0;
    REG16(0x04001050) = 0;
    REG16(0x0400006C) = 0;          // MASTER_BRIGHT A/B off
    REG16(0x0400106C) = 0;
    fill(FB_TOP, COL_BG);
    fill(FB_BOT, COL_BG);
}

static void draw_top(void)
{
    char buf[16];
    puts_at(FB_TOP, 0, 0, "melonDS timing test 1", COL_TITLE);
    puts_right(FB_TOP, 41, 0, "ARM9", COL_TITLE);
    puts_at(FB_TOP, 0, 1, "cycles/iter", COL_HEAD);
    for (int c = 0; c < N_COLS9; c++)
        puts_right(FB_TOP, 14 + 9 * (c + 1), 1, colName[c], COL_HEAD);

    int row = 2;
    for (int t = 0; t < N_TESTS9; t++)
    {
        if (t > 0 && tests9[t].use_ram != tests9[t - 1].use_ram)
            puts_at(FB_TOP, 0, row++, "data in main RAM", COL_HEAD);
        puts_at(FB_TOP, 0, row, tests9[t].name, COL_TEXT);
        for (int c = 0; c < N_COLS9; c++)
        {
            fmt_fixed(buf, RESULTS->arm9[t][c]);
            puts_right(FB_TOP, 14 + 9 * (c + 1), row, buf, COL_TEXT);
        }
        row++;
    }

    puts_at(FB_TOP, 0, 23, "SCFG_CLK", COL_HEAD);
    fmt_hex(buf, RESULTS->scfg_clk, 4);
    puts_at(FB_TOP, 9, 23, buf, COL_TEXT);
    puts_at(FB_TOP, 15, 23, "EXT9", COL_HEAD);
    fmt_hex(buf, RESULTS->scfg_ext, 8);
    puts_at(FB_TOP, 20, 23, buf, COL_TEXT);
}

static void draw_bottom(int ok)
{
    char buf[16];
    puts_at(FB_BOT, 0, 0, "ARM7 multiply", COL_TITLE);
    puts_right(FB_BOT, 41, 0, "ARM7", COL_TITLE);
    if (!ok)
    {
        puts_at(FB_BOT, 0, 2, "no response from ARM7", COL_BAD);
        return;
    }

    puts_at(FB_BOT, 0, 1, "cycles/instr", COL_HEAD);
    puts_at(FB_BOT, 0, 2, "Rs (T: Rd)", COL_HEAD);
    for (int o = 0; o < N_OPS7; o++)
        puts_right(FB_BOT, 10 + 6 * (o + 1), 2, ops7[o], COL_HEAD);

    for (int v = 0; v < N_VALS7; v++)
    {
        fmt_hex(buf, vals7[v], 8);
        puts_at(FB_BOT, 0, 3 + v, buf, COL_TEXT);
        for (int o = 0; o < N_OPS7; o++)
        {
            fmt_fixed(buf, RESULTS->arm7[v][o]);
            puts_right(FB_BOT, 10 + 6 * (o + 1), 3 + v, buf, COL_TEXT);
        }
    }

    puts_at(FB_BOT, 0, 12, "NOP x8 loop", COL_HEAD);
    puts_at(FB_BOT, 0, 13, "ARM", COL_TEXT);
    fmt_fixed(buf, RESULTS->arm7_base[0]);
    puts_right(FB_BOT, 16, 13, buf, COL_TEXT);
    puts_at(FB_BOT, 0, 14, "Thumb", COL_TEXT);
    fmt_fixed(buf, RESULTS->arm7_base[1]);
    puts_right(FB_BOT, 16, 14, buf, COL_TEXT);
}

int main(void)
{
    REG16(IPCSYNC) = 0;

    volatile struct Results* r = RESULTS;
    r->magic = 0;
    r->state = 0;
    r->version = RESULT_VERSION;
    r->iters9 = ITERS9;
    r->scfg_clk = REG16(0x04004004);
    r->scfg_ext = REG32(0x04004008);

    // if launched in DSi mode at 134 MHz, drop ARM9 back down to 67 MHz
    if (r->scfg_clk & 1)
    {
        REG16(0x04004004) = r->scfg_clk & ~1;
        for (volatile int i = 0; i < 64; i++) {}
    }

    setup_video();
    puts_at(FB_TOP, 0, 0, "running...", COL_TEXT);

    for (int i = 0; i < 32; i++)
        SCRATCH[i] = RAM_SCRATCH[i] = 1;

    u32 size = k9_end - k9_begin;
    for (int c = 0; c < N_COLS9; c++)
        memcpy((void*)colBase[c], k9_begin, size);
    icache_invalidate();

    for (int t = 0; t < N_TESTS9; t++)
    {
        for (int c = 0; c < N_COLS9; c++)
        {
            kfn k = (kfn)(colBase[c] + (u32)(tests9[t].code - k9_begin));
            r->arm9[t][c] = per_iter(k, ITERS9, tests9[t].use_ram ? RAM_SCRATCH : SCRATCH);
        }
    }
    r->state = 1;
    r->magic = RESULT_MAGIC;

    fill(FB_TOP, COL_BG);
    draw_top();

    REG16(IPCSYNC) = SYNC_ARM7_GO << 8;
    int ok = 0;
    for (u32 i = 0; i < 100000000; i++)
    {
        if ((REG16(IPCSYNC) & 0xF) == SYNC_ARM7_DONE)
        {
            ok = 1;
            break;
        }
    }
    r->state = ok ? 2 : 3;
    draw_bottom(ok);

    for (;;) {}
}
