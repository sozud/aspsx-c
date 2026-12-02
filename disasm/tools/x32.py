"""FlashTek X-32VM executables (ASPSX 2.21 / 2.34, ASPSXD 2.56).

Layout: 18297 bytes of extender (MZ stub, DOS extender, the 'B23X' header
at 0x28) followed by the flat 32-bit application image. The image size is
stored at 0x34 (header) and 0x54D (inside the extender); the code starts
at image offset 0x10 (the jmp at 0 is the "wrong environment" exit).
"""
import struct

EXT_SIZE = 18297
SIZE_FIELDS = (0x34, 0x54D)
# The binder also writes image offsets of a few of the program's variables
# into the extender (the X-32 information block it fills in at load time:
# zero-base pointer, memory size...). Per version (keyed by image size):
# extender field -> image offset it holds.
REFS = {0xA580: {0x631: 0xA49E, 0x635: 0x89B2, 0x639: 0xA4AC, 0x63D: 0x89B4,
                 0x641: 0x89B4, 0x3E03: 0x89B4, 0x45B8: 0x89B4,
                 0x4148: 0x89B2, 0x225B: 0xA410, 0x2298: 0xA410,
                 0x32D5: 0xA410, 0x2252: 0xA414, 0x228E: 0xA414,
                 0x45E1: 0xA44C, 0x4641: 0xA498, 0x467D: 0xA49C,
                 0x1AF8: 0xA49E, 0x1F15: 0xA49E, 0x1FBA: 0xA49E,
                 0x3336: 0xA49E, 0x466D: 0xA49E, 0x4675: 0xA4A4,
                 0x15E1: 0xA4A6, 0x160E: 0xA4A6, 0x16DD: 0xA4A6,
                 0x16E4: 0xA4AA},
        0xE0D0: {0x621: 0xDAD2, 0x625: 0xC514, 0x629: 0xDAE0, 0x62D: 0xC516,
                 0x631: 0xC516, 0x3E03: 0xC516, 0x45B8: 0xC516,
                 0x4148: 0xC514, 0x225B: 0xDA44, 0x2298: 0xDA44,
                 0x32D5: 0xDA44, 0x2252: 0xDA48, 0x228E: 0xDA48,
                 0x45E1: 0xDA80, 0x4641: 0xDACC, 0x467D: 0xDAD0,
                 0x1AF8: 0xDAD2, 0x1F15: 0xDAD2, 0x1FBA: 0xDAD2,
                 0x3336: 0xDAD2, 0x466D: 0xDAD2, 0x4675: 0xDAD8,
                 0x15E1: 0xDADA, 0x160E: 0xDADA, 0x16DD: 0xDADA,
                 0x16E4: 0xDADE}}
ENTRY = 0x10
# program entry points by image size (the jmp at offset 0 is the
# "needs the DOS extender" exit): 2.21 starts at 0x10, 2.34 at 0x8B (Watcom
# startup after its copyright string)
ENTRIES = {0xA580: [0x10], 0xE0D0: [0x8B]}


def load(path):
    d = open(path, 'rb').read()
    ext, img = d[:EXT_SIZE], d[EXT_SIZE:]
    assert ext[0x28:0x2C] == b'B23X', path
    for f in SIZE_FIELDS:
        assert struct.unpack_from('<I', ext, f)[0] == len(img), (path, f)
    return ext, img


def refs(ext):
    return REFS.get(struct.unpack_from('<I', ext, 0x34)[0], {})


def build(ext, img, moved=None):
    """moved: original image offset -> new offset (from the x32_ref_
    labels of the source)."""
    ext = bytearray(ext)
    fields = refs(ext)
    for f in SIZE_FIELDS:
        struct.pack_into('<I', ext, f, len(img))
    for f, off in fields.items():
        struct.pack_into('<I', ext, f, (moved or {}).get(off, off))
    return bytes(ext) + bytes(img)


if __name__ == '__main__':
    import sys
    e, i = load(sys.argv[1])
    print(f'extender {len(e)} bytes, image {len(i)} bytes ({len(i):#x})')
