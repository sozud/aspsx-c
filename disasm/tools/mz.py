"""Minimal MZ (DOS .EXE) reader for the ASPSX 1.x disassembly."""
import struct
from dataclasses import dataclass, field


@dataclass
class MZ:
    raw: bytes
    hdr: tuple
    image: bytes
    relocs: list = field(default_factory=list)  # (seg, off) as stored

    @property
    def entry(self):  # linear image offset of CS:IP
        return self.cs * 16 + self.ip

    @property
    def ip(self): return self.hdr[10]
    @property
    def cs(self): return self.hdr[11]
    @property
    def ss(self): return self.hdr[7]
    @property
    def sp(self): return self.hdr[8]
    @property
    def minalloc(self): return self.hdr[5]
    @property
    def maxalloc(self): return self.hdr[6]

    def reloc_sites(self):
        """Linear image offsets of every relocated word."""
        return sorted(s * 16 + o for s, o in self.relocs)

    def word(self, lin):
        return struct.unpack_from('<H', self.image, lin)[0]


def load(path):
    raw = open(path, 'rb').read()
    if raw[:2] not in (b'MZ', b'ZM'):
        raise ValueError(f'{path}: not an MZ executable')
    hdr = struct.unpack_from('<14H', raw, 0)
    # hdr: sig, last, pages, nreloc, hdrpara, minalloc, maxalloc,
    #      ss, sp, csum, ip, cs, relocoff, overlay
    size = (hdr[2] - 1) * 512 + (hdr[1] or 512)
    image = raw[hdr[4] * 16:size]
    relocs = [struct.unpack_from('<HH', raw, hdr[12] + 4 * i)[::-1]
              for i in range(hdr[3])]
    # stored as (off, seg); return (seg, off)
    return MZ(raw, hdr, image, relocs)


if __name__ == '__main__':
    import sys
    m = load(sys.argv[1])
    print(f'image {len(m.image)} bytes, entry {m.cs:04x}:{m.ip:04x} '
          f'(lin {m.entry:05x}), ss:sp {m.ss:04x}:{m.sp:04x}, '
          f'min/max alloc {m.minalloc}/{m.maxalloc}, {len(m.relocs)} relocs')
    segs = sorted({m.word(l) for l in m.reloc_sites()})
    print('relocated segment values:', ' '.join(f'{s:04x}' for s in segs))
