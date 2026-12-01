#!/usr/bin/env python3
# Packs arm9.bin and arm7.bin into a minimal NDS ROM.
# usage: mkrom.py arm9.bin arm7.bin out.nds
import struct, sys

ARM9_ADDR = 0x02000000
ARM7_ADDR = 0x037F8000


def crc16(data, crc=0xFFFF):
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = (crc >> 1) ^ 0xA001 if crc & 1 else crc >> 1
    return crc


def align(n, a):
    return (n + a - 1) & ~(a - 1)


def pad(b, a):
    return b + bytes(align(len(b), a) - len(b))


def banner():
    bmp = bytes([0x11] * 0x200)
    pal = struct.pack("<16H", 0x0000, 0x294A, *([0] * 14))
    title = "melonDS timing test\nARM9 / ARM7 cycle tests".encode("utf-16-le")
    title = title + bytes(0x100 - len(title))
    body = bmp + pal + title * 6
    data = bytearray(0x840)
    data[0x20:0x20 + len(body)] = body
    struct.pack_into("<HH", data, 0, 1, crc16(data[0x20:0x840]))
    return bytes(data)


def main():
    arm9 = pad(open(sys.argv[1], "rb").read(), 4)
    arm7 = pad(open(sys.argv[2], "rb").read(), 4)
    fnt = struct.pack("<IHH", 8, 0xF000, 1) + b"\0"

    off9 = 0x200
    off7 = align(off9 + len(arm9), 0x200)
    offfnt = align(off7 + len(arm7), 0x200)
    offfat = align(offfnt + len(fnt), 0x200)
    offbanner = offfat
    end = offbanner + 0x840

    h = bytearray(0x200)
    h[0x00:0x0C] = b"MDS TIMING\0\0"
    h[0x0C:0x10] = b"####"
    h[0x10:0x12] = b"00"
    cap = 0
    while (0x20000 << cap) < end:
        cap += 1
    h[0x14] = cap
    struct.pack_into("<IIII", h, 0x20, off9, ARM9_ADDR, ARM9_ADDR, len(arm9))
    struct.pack_into("<IIII", h, 0x30, off7, ARM7_ADDR, ARM7_ADDR, len(arm7))
    struct.pack_into("<IIII", h, 0x40, offfnt, len(fnt), offfat, 0)
    struct.pack_into("<IIIHH", h, 0x60, 0x00586000, 0x001808F8, offbanner, 0, 0x051E)
    struct.pack_into("<II", h, 0x80, end, 0x4000)
    struct.pack_into("<H", h, 0x15C, 0xCF56)
    struct.pack_into("<H", h, 0x15E, crc16(h[0:0x15E]))

    rom = bytearray(align(end, 0x200))
    rom[0:0x200] = h
    rom[off9:off9 + len(arm9)] = arm9
    rom[off7:off7 + len(arm7)] = arm7
    rom[offfnt:offfnt + len(fnt)] = fnt
    rom[offbanner:offbanner + 0x840] = banner()
    open(sys.argv[3], "wb").write(rom)


if __name__ == "__main__":
    main()
