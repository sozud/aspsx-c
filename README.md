# aspsx-c

A C implementation of ASPSX, the assembler from the Psy-Q Playstation SDK.
The original binaries are handwritten ASM so this has an
extensive test suite to ensure correctness. Currently supported versions: 1.05, 1.07, 2.21, 2.34,
2.56.

## Build

    make            # build
    make check      # runs tests

## Usage

    aspsx --as=2.34 -G0 file.s -ofile.obj

* `--as=<version>` (or `ASPSX_VERSION`) chooses the version.
* `--lf` accepts Unix line ends (the originals only read CRLF).
* `--gas` writes GNU as source instead of a Psy-Q object, for projects that
  link with GNU binutils (drop in replacement for maspsx).

Details: [docs/options.md](docs/options.md).

## Correctnesss

* Differences that remain are on inputs the originals reject or crash on [docs/known-differences.md](docs/known-differences.md).
* ASPSX 2.56's FPU and MIPS II-IV op-codes (unused by PlayStation code) are
  not implemented.
* Per-version behaviour: [docs/versions.md](docs/versions.md). 
* Testing and
  coverage: [docs/testing.md](docs/testing.md), [docs/coverage.md](docs/coverage.md).

## The disassembly

The C was written from a disassembly of the executables [disasm/README.md](disasm/README.md).
