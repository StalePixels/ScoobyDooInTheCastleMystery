"""The original's memory as the running game has it, read from the player's tape image.

MEM is 64K. SRC[address] is the offset in the file of the byte there, or -1.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
os.makedirs(OUT, exist_ok=True)
with open(os.path.join(ROOT, 'original', 'SCOOBYDO.TAP'), 'rb') as f:
    TAPE = f.read()

# Offset in the file, length, address.
BLOCKS = [(163, 7168, 0x4000), (7356, 40465, 0x61A8)]
START = 0x61A8

MEM, SRC = bytearray(65536), [-1] * 65536


def place(offset, length, address):
    MEM[address:address + length] = TAPE[offset:offset + length]
    for n in range(length):
        SRC[address + n] = offset + n


for block in BLOCKS:
    place(*block)
# The loader's last step copies 0x5A8 bytes from 0xFA11 to 0x5C00.
place(SRC[0xFA11], 0x5A8, 0x5C00)
