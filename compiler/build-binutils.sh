#!/bin/bash
# build-binutils.sh: builds the assembler, the linker and the other tools of GNU binutils for both processors into build/toolchain.
set -euo pipefail
# Other versions of make, bison or ar in PATH can break this build.
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
cd "$(dirname "$0")/.."
version=2.43.1
sum=13f74202a3c4c51118b797a39ea4200d3f6cfbe224da6d1d95bb938480132dfd
out=$PWD/build/toolchain src=$PWD/build/toolchain/binutils-$version tar=binutils-$version.tar.xz
mkdir -p "$out"
cd "$out"
[ -f $tar ] || { curl -fsSL -o $tar.part "https://ftp.gnu.org/gnu/binutils/$tar" && mv $tar.part $tar; }
echo "$sum  $tar" | shasum -a 256 -c - > /dev/null || { echo "$out/$tar has a wrong checksum. Delete it and try again."; exit 1; }
[ -d "$src" ] || { mkdir -p new && tar xf $tar -C new && mv "new/binutils-$version" "$src"; }
one() {
  local obj=$out/obj-$version-$1
  mkdir -p "$obj"
  cd "$obj"
  { [ -f Makefile ] || "$src/configure" --target="$1" --prefix="$out/$1" --disable-nls --disable-gdb --disable-gprof \
      --disable-gprofng --disable-werror --with-system-zlib --without-zstd --disable-plugins MAKEINFO=true
    make -j6 MAKEINFO=true all-gas all-ld all-binutils
    make MAKEINFO=true install-gas install-ld install-binutils; } > build.log 2>&1 ||
    { grep -nE "error|\*\*\*" build.log | head; echo "The log is $obj/build.log."; return 1; }
  "$out/$1/bin/$1-as" --version | head -1
}
one powerpc-eabi & a=$!
one m68k-elf & b=$!
bad=0
wait $a || bad=1
wait $b || bad=1
exit $bad
