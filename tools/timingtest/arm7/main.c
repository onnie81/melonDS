#include "../common.h"

#define ITERS7 256
#define REPEATS 3

typedef void (*kfn)(u32 n, u32 val);

void k7_nop8(u32, u32);
void k7_tnop8(u32, u32);
void k7_mul(u32, u32);
void k7_mla(u32, u32);
void k7_umull(u32, u32);
void k7_smull(u32, u32);
void k7_tmul(u32, u32);

static const kfn ops[N_OPS7] = { k7_mul, k7_mla, k7_umull, k7_smull, k7_tmul };

static u32 timed(kfn k, u32 n, u32 val)
{
    REG16(TM0CNT_H) = 0;
    REG16(TM1CNT_H) = 0;
    REG16(TM0CNT_L) = 0;
    REG16(TM1CNT_L) = 0;
    REG16(TM1CNT_H) = 0x84;
    REG16(TM0CNT_H) = 0x80;
    k(n, val);
    REG16(TM0CNT_H) = 0;
    return REG16(TM0CNT_L) | ((u32)REG16(TM1CNT_L) << 16);
}

// run n and 2n iterations and take the difference to cancel call/timer overhead
static u32 span(kfn k, u32 val)
{
    u32 a = ~0u;
    u32 b = ~0u;
    for (int i = 0; i < REPEATS; i++)
    {
        u32 t = timed(k, ITERS7, val);
        if (t < a)
            a = t;
        t = timed(k, 2 * ITERS7, val);
        if (t < b)
            b = t;
    }
    return b - a;
}

void main7(void)
{
    REG16(IPCSYNC) = 0;
    while ((REG16(IPCSYNC) & 0xF) != SYNC_ARM7_GO) {}

    volatile struct Results* r = RESULTS;
    u32 baseArm = span(k7_nop8, 0);
    u32 baseThumb = span(k7_tnop8, 0);

    r->iters7 = ITERS7;
    r->arm7_base[0] = udiv(baseArm * 100 + ITERS7 / 2, ITERS7);
    r->arm7_base[1] = udiv(baseThumb * 100 + ITERS7 / 2, ITERS7);

    for (int v = 0; v < N_VALS7; v++)
    {
        for (int o = 0; o < N_OPS7; o++)
        {
            u32 t = span(ops[o], vals7[v]);
            u32 base = (o == 4) ? baseThumb : baseArm;
            s32 d = (s32)(t - base);
            if (d < -(s32)(8 * ITERS7))
                r->arm7[v][o] = 0;
            else
                r->arm7[v][o] = udiv((u32)(d + 8 * ITERS7) * 100 + 4 * ITERS7, 8 * ITERS7);
        }
    }

    REG16(IPCSYNC) = SYNC_ARM7_DONE << 8;
    for (;;) {}
}
