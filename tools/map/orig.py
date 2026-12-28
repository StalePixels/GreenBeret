"""Memory of the original as the running game has it, from the tape in original/."""
import os

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FILE = os.path.join(TOP, 'original', 'Green Beret.tap')
# (offset in the file, address in memory, length)
PIECES = ((8939, 0x5B00, 10304), (19247, 0x8800, 20000), (39251, 0xD620, 9000), (48255, 0xF948, 1384))

if not os.path.exists(FILE):
    raise SystemExit('put the original in original/: Green Beret.tap')
TAPE = open(FILE, 'rb').read()
MEM = bytearray(65536)
AT = [None] * 65536             # the offset in the file of each address
for _off, _adr, _len in PIECES:
    MEM[_adr:_adr + _len] = TAPE[_off:_off + _len]
    AT[_adr:_adr + _len] = range(_off, _off + _len)
MEM[0x8340:0x8800] = bytes(0x4C0)       # the buffer of the scenery: the loader clears it
MEM[0x800A:0x800C] = b'\0\0'            # and these two bytes


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def zigzag(a, wide, high):
    """A picture with rows that go right, then left, in turn: the rows, all going right."""
    rows = []
    for y in range(high):
        r = bytes(MEM[a + y * wide:a + (y + 1) * wide])
        rows.append(r[::-1] if y & 1 else r)
    return rows


def pieces(a, n):
    """[(offset, length)] of n bytes at address a."""
    out = []
    for x in range(a, a + n):
        o = AT[x]
        if o is None:
            raise SystemExit('%04x is not in the tape' % x)
        if out and sum(out[-1]) == o:
            out[-1][1] += 1
        else:
            out.append([o, 1])
    return [tuple(p) for p in out]
