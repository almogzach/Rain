#!/usr/bin/env python3
"""Rain for Clouds — checks a dual-boot image (from 0x08008000):
  - slot A (Overcast) and slot B (Rain) each end with a valid image footer,
    with the CRC each firmware checks at boot (slot A: Overcast's, without
    the setup area; slot B: the whole image);
  - each slot starts with a vector table the boot stub accepts;
  - the gap between them is erased flash and nothing reaches the boot record
    (sector 9) or the saved sounds (sectors 10 and 11).
Usage: dual_image_test.py <dual.bin>"""
import struct
import sys
import zlib

APP = 0x08008000
SLOT_A = 0x0800C000
SLOT_B = 0x08040000
RECORD = 0x080A0000
SETUP_START, SETUP_END = 0x200, 0x4000
MAGIC = 0x4d493450
checks = failures = 0


def check(cond, msg):
  global checks, failures
  checks += 1
  print(('  ok:   ' if cond else '  FAIL: ') + msg)
  if not cond:
    failures += 1


def find_footer(image, start, end):
  """The footer: magic, length (from the image start), crc, ~crc."""
  for off in range(end - 16, start, -4):
    magic, length, crc, inv = struct.unpack_from('<IIII', image, off)
    if magic == MAGIC and length == off - start and crc ^ inv == 0xffffffff:
      return off, crc
  return None, None


def table_ok(image, base):
  sp, reset = struct.unpack_from('<II', image, base - APP)
  return sp == 0x20020000 and reset & 1 and 0 <= reset - base < 0x80000


def main():
  d = open(sys.argv[1], 'rb').read()
  print('dual image: %d bytes, ends at 0x%08x' % (len(d), APP + len(d)))
  check(APP + len(d) <= RECORD, 'ends below the boot record (sector 9)')
  a_end, a_crc = find_footer(d, 0, SLOT_B - APP)
  check(a_end is not None, 'slot A: footer found (%d bytes)' % (a_end or 0))
  if a_end:
    crc = zlib.crc32(d[:SETUP_START])
    crc = zlib.crc32(d[SETUP_END:a_end], crc) & 0xffffffff
    check(crc == a_crc, 'slot A: CRC as Overcast checks it (%08x)' % crc)
    gap = d[a_end + 16:SLOT_B - APP]
    check(all(b == 0xff for b in gap), 'gap of %d bytes is erased flash' % len(gap))
  check(table_ok(d, SLOT_A), 'slot A: vector table')
  check(table_ok(d, SLOT_B), 'slot B: vector table')
  b_end, b_crc = find_footer(d, SLOT_B - APP, len(d))
  check(b_end is not None and b_end + 16 == len(d), 'slot B: footer at the end')
  if b_end:
    crc = zlib.crc32(d[SLOT_B - APP:b_end]) & 0xffffffff
    check(crc == b_crc, 'slot B: CRC of the whole image (%08x)' % crc)
  print('%d checks, %d failures' % (checks, failures))
  sys.exit(1 if failures else 0)


if __name__ == '__main__':
  main()
