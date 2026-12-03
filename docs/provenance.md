# Provenance

* The C program (`src/`) was written from a documented disassembly of the
  fourteen ASPSX executables (SN Systems). No vendor source was used; the
  original's behaviour, including its bugs where they affect output, is
  reproduced from the disassembly.
* `src/wfloat.c` reproduces the behaviour of the Watcom C 10.x library's
  `strtod` and double-to-float conversion as linked into ASPSX 2.x (the
  originals convert float literals with it). It was written from the
  disassembly of the routines inside the ASPSX executables, not from
  Watcom or Open Watcom source.
* `disasm/` contains no code from the executables: only the generator, the
  routine / label names and comments written for this project, lists of
  instruction encodings (`2x/raw*.txt`) the original's compiler chose
  that a reassembly must keep, and code / data boundaries (`2x/hints*.txt`,
  `2x/data*.txt`) as addresses. The disassembly itself is produced from
  your own copies of the executables (`disasm/regen.sh`).
* The test cases were written for this project; the goldens are the
  originals' results on them.
