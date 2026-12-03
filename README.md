# aspsx-c

A C implementation of ASPSX, the assembler from the Psy-Q Playstation SDK.
The original binaries are handwritten ASM so this has an
extensive test suite to ensure correctness. Supported versions: 1.05,
1.07, 2.08, 2.21, 2.34, 2.56, 2.56D, 2.67, 2.72D, 2.77, 2.79, 2.79D, 2.81,
2.86.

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

## Correctness

* Differences that remain are on inputs the originals reject or crash on [docs/known-differences.md](docs/known-differences.md).
* Per-version behaviour: [docs/versions.md](docs/versions.md). 
* Testing and
  coverage: [docs/testing.md](docs/testing.md), [docs/coverage.md](docs/coverage.md).

## The disassembly

The C was written from a disassembly of the executables [disasm/README.md](disasm/README.md).
