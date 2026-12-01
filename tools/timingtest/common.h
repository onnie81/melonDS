#pragma once

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;

#define REG8(a)  (*(volatile u8*)(a))
#define REG16(a) (*(volatile u16*)(a))
#define REG32(a) (*(volatile u32*)(a))

#define TM0CNT_L 0x04000100
#define TM0CNT_H 0x04000102
#define TM1CNT_L 0x04000104
#define TM1CNT_H 0x04000106
#define IPCSYNC  0x04000180
#define IME      0x04000208

#define SYNC_ARM7_GO   0x5
#define SYNC_ARM7_DONE 0xA

#define RESULT_MAGIC 0x5454444D // "MDTT"
#define RESULT_VERSION 1

#define N_TESTS9 20
#define N_COLS9 3
#define N_VALS7 8
#define N_OPS7 5

static const u32 vals7[N_VALS7] = {
    0x00000012, 0x00001234, 0x00123456, 0x12345678,
    0xFFFFFFF0, 0xFFFFF000, 0xFFF00000, 0x80000000,
};

// uncached on the ARM9 side so ARM7 and debuggers see writes directly
struct Results
{
    u32 magic;
    u32 version;
    u32 state;                   // 1: ARM9 done, 2: ARM7 done, 3: ARM7 timed out
    u32 scfg_clk;
    u32 scfg_ext;
    u32 iters9;
    u32 iters7;
    u32 reserved;
    u32 arm9[N_TESTS9][N_COLS9]; // hundredths of an ARM9 cycle per iteration
    u32 arm7_base[2];            // hundredths of an ARM7 cycle for the 8x NOP baselines (ARM, Thumb)
    u32 arm7[N_VALS7][N_OPS7];   // hundredths of an ARM7 cycle per multiply
};

#define RESULTS ((volatile struct Results*)0x023F0000)

static inline u32 udiv(u32 n, u32 d)
{
    u32 q = 0;
    u32 r = 0;
    for (int i = 31; i >= 0; i--)
    {
        r = (r << 1) | ((n >> i) & 1);
        if (r >= d)
        {
            r -= d;
            q |= 1u << i;
        }
    }
    return q;
}
