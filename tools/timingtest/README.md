# melonDS timing test

Small bare-metal NDS ROM (no libnds) that times a set of ARM9 and ARM7 loops with the hardware timers and prints the cycle counts on both screens. Put together to check the ARM64 JIT timing fixes for [#2813](https://github.com/melonDS-emu/melonDS/issues/2813) against real hardware.

## Running

`timingtest.nds` is already built and checked in. Run it from a flashcart or from TWiLight Menu++ forced to DS mode; it takes around a second and leaves both result tables on screen (if you're posting hardware results, a photo of both screens is all that's needed).

`SCFG_CLK` / `EXT9` at the bottom of the top screen should show `0000 00000000` on a DS, DS Lite, or DSi in DS mode. Anything else means it booted in DSi mode. The ROM drops ARM9 back down to 67 MHz in that case, though memory timings might still be slightly different.

In melonDS, use direct boot. The raw numbers are also written to `0x023F0000` (`struct Results` in `common.h`) so headless test harnesses can read them directly.

## What it measures

**Top screen (ARM9):** cycles per loop iteration, with each loop copied to and run from:
- `ITCM`
- `RAM`: main RAM via an uncached MPU region (region 2)
- `RAM+IC`: main RAM with the instruction cache enabled

D-cache and write buffer stay off. Branch loops read scratch data from DTCM, while everything below "data in main RAM" uses uncached main RAM. Each number is `(T(2n) - T(n)) / n` with `n = 1024` (minimum of 3 runs) to cancel out call and timer setup overhead.

| Row | Loop |
|---|---|
| B loop | `subs; beq out; b loop` |
| BX, BLX reg, MOV PC, LDR PC, LDM {PC} | same, replacing `b` |
| T BX aligned / unalign | Thumb `subs; beq out; bx r2` (word vs halfword aligned target) |
| T BNE taken | Thumb `subs; bne loop` |
| T BEQ+B | Thumb `subs; beq out; b loop` |
| NOP x4 .. ADDEQ x4 skip | 4x instruction then `subs; bne loop` (`NE` runs, `EQ` skipped) |
| mixed cond | `ldr; cmp; strne; streq; ldrne; ldreq; subs; bne` |

**Bottom screen (ARM7, code in WRAM):** cycles per instruction for `MUL`, `MLA`, `UMULL`, and `SMULL` with `Rs` set to the value in the first column, plus Thumb `MUL` (`T.MUL`) with `Rd` set to that value. Each loop executes 8 copies per iteration; the 8-NOP baseline loop (printed at the bottom) is subtracted and 1 cycle added back.

## Building

Needs `arm-none-eabi-gcc` (`gcc-arm-none-eabi` on Ubuntu) and Python 3:

```sh
make
```

`make font` regenerates `arm9/font.h` from the public-domain X11 misc-fixed 5x7 font (needs `xfonts-base` and Pillow).

## Reference melonDS results

Run on melonDS master (`ff972523`) built for x64 and ARM64 (under `qemu-user`). The interpreter matches on both hosts, and the ARM64 JIT in current melonDS-android gives the same numbers as master.

### ARM9 (cycles/iter)

| Test | Interp ITCM | Interp RAM | Interp RAM+IC | ARM64 JIT ITCM | ARM64 JIT RAM | ARM64 JIT RAM+IC |
|---|--:|--:|--:|--:|--:|--:|
| B loop | 4 | 72 | 6 | 4.04 | 72.04 | 20.06 |
| BX | 4 | 72 | 6 | 4.04 | 52.02 | 18.08 |
| BLX reg | 4 | 72 | 6 | 4.04 | 52.02 | 18.08 |
| MOV PC | 5 | 90 | 7 | 5.04 | 70.02 | 19.08 |
| LDR PC | 5 | 90 | 7 | 5.04 | 70.02 | 19.08 |
| LDM {PC} | 5 | 90 | 7 | 5.04 | 70.01 | 19.09 |
| T BX aligned | 2 | 36 | 4 | 3.04 | 34.05 | 17.08 |
| T BX unalign | 3 | 54 | 5 | 2.04 | 26 | 9.06 |
| T BNE taken | 2 | 36 | 4 | 2.04 | 36.05 | 4.07 |
| T BEQ+B | 2 | 36 | 4 | 2.04 | 36.05 | 4.07 |
| NOP x4 | 7 | 126 | 11 | 8.04 | 144.08 | 12.07 |
| LDR x4 | 75 | 174 | 79 | 76.04 | 192.08 | 80.06 |
| LDRNE x4 run | 75 | 174 | 79 | 80.05 | 264.18 | 84.10 |
| LDREQ x4 skip | 7 | 126 | 11 | 8.04 | 144.08 | 12.07 |
| STR x4 | 75 | 174 | 79 | 76.04 | 192.08 | 80.06 |
| STRNE x4 run | 75 | 174 | 79 | 80.05 | 264.18 | 84.10 |
| STREQ x4 skip | 7 | 126 | 11 | 8.04 | 144.08 | 12.07 |
| ADDNE x4 run | 7 | 126 | 11 | 8.04 | 144.08 | 12.06 |
| ADDEQ x4 skip | 7 | 126 | 11 | 4.03 | 71.98 | 8.03 |
| mixed cond | 60 | 198 | 64 | 63.04 | 252.13 | 67.08 |

With the fixes applied, both x64 and ARM64 JITs land 0.02-0.05 above the interpreter on every row except `ADDEQ x4 skip` (3.02 / 54 / 7.04), where both JITs charge 0 cycles for a skipped conditional ALU op while the interpreter charges one fetch.

### ARM7 (cycles/instr: MUL / MLA / UMULL / SMULL / T.MUL)

| Rs (Thumb: Rd) | Interpreter | ARM64 JIT (before) | x64 JIT | ARM7TDMI manual |
|---|---|---|---|---|
| `00000012` | 2 3 3 3 2 | 2 4 2 2 3 | 1 1 1 1 1 | 2 3 3 3 2 |
| `00001234` | 3 4 4 4 3 | 2 4 2 2 3 | 2 2 2 2 1 | 3 4 4 4 3 |
| `00123456` | 4 5 5 5 4 | 2 4 2 2 3 | 3 3 3 3 1 | 4 5 5 5 4 |
| `12345678` | 5 6 6 6 5 | 2 4 2 2 3 | 4 4 4 4 1 | 5 6 6 6 5 |
| `FFFFFFF0` | 2 3 6 3 5 | 2 4 2 2 3 | 1 1 4 1 1 | 2 3 6 3 2 |
| `FFFFF000` | 3 4 6 4 5 | 2 4 2 2 3 | 2 2 4 2 1 | 3 4 6 4 3 |
| `FFF00000` | 4 5 6 5 5 | 2 4 2 2 3 | 3 3 4 3 1 | 4 5 6 5 4 |
| `80000000` | 5 6 6 6 5 | 2 4 2 2 3 | 4 4 4 4 1 | 5 6 6 6 5 |

With the four commits on `arm64-jit-branch-cycles`, the ARM64 JIT matches the interpreter on every ARM7 row. Note that the interpreter treats Thumb `MUL` `Rd` as unsigned, so negative values cost 5 cycles there instead of the manual's signed early-termination count.
