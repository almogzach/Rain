#!/usr/bin/env python3
# Rain for Clouds — composes the dual-boot image: Overcast (slot A, written
# from 0x08008000 with the boot stub and setup block) then Rain (slot B,
# 0x08040000). The stock bootloader writes flash in one straight run from
# 0x08008000, so the gap between the two is filled with erased bytes (0xff).
#
#   make_dual.py <overcast_final.bin> <rain_b_final.bin> <dual.bin>
#                [<rain_a_final.bin>]
#
# With Rain's own slot A image as the last argument, also checks that
# Overcast carries the same (dual-boot) stub as Rain was built with.
import struct
import sys

APP = 0x08008000
SLOT_A = 0x0800C000
SLOT_B = 0x08040000


def main():
  a_path, b_path, dst = sys.argv[1:4]
  ref = open(sys.argv[4], 'rb').read() if len(sys.argv) > 4 else None
  a = open(a_path, 'rb').read()
  b = open(b_path, 'rb').read()
  if len(a) > SLOT_B - APP:
    sys.exit('slot A image (%d bytes) runs into slot B' % len(a))
  stub = a[:0x200]
  sp, reset = struct.unpack_from('<II', stub, 0)
  if sp != 0x20020000 or not (APP < reset < APP + 0x200):
    sys.exit('slot A image has no boot stub')
  if ref is not None and ref[:0x200] != stub:
    sys.exit('Overcast and Rain were built with different boot stubs')
  if struct.unpack_from('<II', a, SLOT_A - APP)[0] != 0x20020000:
    sys.exit('slot A image has no vector table at 0x%08x' % SLOT_A)
  if struct.unpack_from('<I', b, 0)[0] != 0x20020000:
    sys.exit('slot B image has no vector table')
  image = a + b'\xff' * (SLOT_B - APP - len(a)) + b
  open(dst, 'wb').write(image)
  print('dual image: slot A %d bytes, gap %d, slot B %d bytes; %d bytes '
        '(%d blocks of 16 KB)' % (len(a), SLOT_B - APP - len(a), len(b),
                                  len(image), (len(image) + 16383) // 16384))


if __name__ == '__main__':
  main()
