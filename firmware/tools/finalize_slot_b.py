#!/usr/bin/env python3
# Rain for Clouds — seals a slot B image (dual boot, firmware at 0x08040000).
#
#   finalize_slot_b.py <in.bin> <in.elf> <out.bin>
#
# Checks the vector table (at 0x08040000, SP = top of SRAM, Thumb reset
# handler inside the slot, as the boot stub requires), that the setup block
# Rain reads is Overcast's in sector 2, and that the image ends below the
# boot record (sector 9). Appends the image footer (magic, length, CRC32 of
# the whole image, ~CRC32) that Rain verifies at every boot.
import struct
import subprocess
import sys
import zlib

SLOT_B = 0x08040000
SLOT_LIMIT = 0x080A0000  # sector 9: the boot record
CONFIG_ADDRESS = 0x08008200
IMAGE_MAGIC = 0x4d493450


def symbols(elf):
  out = subprocess.run(['arm-none-eabi-nm', '-C', elf], capture_output=True,
                       text=True, check=True).stdout
  table = {}
  for line in out.splitlines():
    parts = line.split(' ', 2)
    if len(parts) == 3:
      table[parts[2]] = int(parts[0], 16)
  return table


def main():
  src, elf, dst = sys.argv[1:4]
  image = bytearray(open(src, 'rb').read())
  sym = symbols(elf)
  if sym.get('g_pfnVectors') != SLOT_B:
    sys.exit('vector table not at 0x%08x' % SLOT_B)
  if sym.get('poly4::kFlashConfig') != CONFIG_ADDRESS:
    sys.exit('setup block not read from 0x%08x' % CONFIG_ADDRESS)
  if 'poly4_boot_stub' in sym:
    sys.exit('the boot stub must not be in a slot B image')
  sp, reset = struct.unpack_from('<II', image, 0)
  if sp != 0x20020000:
    sys.exit('unexpected initial stack pointer %08x' % sp)
  if not (SLOT_B < reset < SLOT_B + len(image)) or not (reset & 1):
    sys.exit('unexpected reset vector %08x' % reset)
  image_end = sym['_sidata'] + (sym['_edata'] - sym['_sdata'])
  if image_end - SLOT_B != len(image):
    sys.exit('image end mismatch: bin %d bytes, _sidata + data = %d'
             % (len(image), image_end - SLOT_B))
  while len(image) % 4:
    image.append(0xff)
  crc = zlib.crc32(bytes(image)) & 0xffffffff
  image += struct.pack('<IIII', IMAGE_MAGIC, len(image), crc, crc ^ 0xffffffff)
  if SLOT_B + len(image) > SLOT_LIMIT:
    sys.exit('image too large: overlaps the boot record (sector 9)')
  open(dst, 'wb').write(image)
  print('slot B image @0x%08x: %d bytes (footer crc %08x); SP=%08x Reset=%08x'
        % (SLOT_B, len(image), crc, sp, reset))


if __name__ == '__main__':
  main()
