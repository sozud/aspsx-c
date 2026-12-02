# aspsx: the Psy-Q ASPSX assembler (1.05 - 2.56) in portable C11.
#
#   make                 build/aspsx
#   make check           golden tests (all versions), plus --lf and --gas
#   make check-slow      the same including the slow cases
#   make sanitize        an ASan / UBSan build, then the golden tests
#   make format          clang-format the sources

CC      ?= cc
CFLAGS  ?= -O2
WARN    := -std=c11 -Wall -Wextra -pedantic
PYTHON  ?= python3
EXE     ?=
BIN     := build/aspsx$(EXE)
SRC     := $(wildcard src/*.c)
HDR     := $(wildcard src/*.h)

all: $(BIN)

$(BIN): $(SRC) $(HDR)
	@mkdir -p build
	$(CC) $(WARN) $(CFLAGS) -o $@ $(SRC) $(LDFLAGS)

check: $(BIN)
	$(PYTHON) tests/run.py check --bin $(BIN) --lf --gas

check-slow: $(BIN)
	$(PYTHON) tests/run.py check --bin $(BIN) --lf --gas --slow

build/aspsx-san$(EXE): $(SRC) $(HDR)
	@mkdir -p build
	$(CC) $(WARN) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined \
		-o $@ $(SRC)

sanitize: build/aspsx-san$(EXE)
	ASAN_OPTIONS=detect_leaks=0 $(PYTHON) tests/run.py check --bin build/aspsx-san$(EXE) --lf --gas

format:
	clang-format -i $(SRC) $(HDR)

clean:
	rm -rf build

.PHONY: all check check-slow sanitize format clean
