# make             builds the compilers, then compiles all sources and compares the result with the ROM set
# make toolchain   builds only the compilers and the assemblers
# make verify      also checks the function list and the disassembly
# make lint        checks the Rust code of the tool

POWERPC := build/gcc-powerpc/cc1
M68K := build/gcc-m68k/cc1
BINUTILS := build/toolchain/done
SOURCES := compiler/gcc-m68k/gcc/toplev.c

.PHONY: all toolchain verify lint
all: asm/done
	./lamach link68
	./lamach link
	@echo "All programs are equal to the ROM."

toolchain: $(POWERPC) $(M68K) $(BINUTILS)

verify: all
	./lamach tile
	./lamach refs
	./lamach livein
	./lamach decode
	./lamach census
	tools/verify-split.sh

lint:
	cd tools/lamach && cargo fmt --all -- --check
	cd tools/lamach && cargo clippy --workspace --all-targets -- -D warnings
	cd tools/lamach && cargo test --release --quiet

$(SOURCES):
	git submodule update --init --depth 1 --filter=blob:none compiler/gcc-powerpc compiler/gcc-m68k

$(M68K): compiler/build-gcc.sh compiler/xm-host.h compiler/gcc-m68k.patch | $(SOURCES)
	compiler/build-gcc.sh m68k

$(POWERPC): compiler/build-gcc.sh compiler/xm-host.h compiler/gcc-powerpc.patch | $(SOURCES)
	compiler/build-gcc.sh powerpc

$(BINUTILS): compiler/build-binutils.sh
	compiler/build-binutils.sh
	touch $@

# This comes first, because a wrong ROM set must stop the build before the downloads.
rom/crom.bin:
	./lamach peek 00000000 1 > /dev/null

asm/done: rom/crom.bin $(POWERPC) $(M68K) $(BINUTILS) $(wildcard config/ppc-*.tsv config/m68k-*.tsv)
	./lamach split
	touch $@
