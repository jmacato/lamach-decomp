#!/bin/bash
# build-gcc.sh powerpc|m68k: builds the C compiler build/gcc-<cpu>/cc1 from the submodule compiler/gcc-<cpu> and its patch.
# It replaces the configure script of GCC, which the history of GCC does not have.
set -euo pipefail
# Other versions of make, bison or ar in PATH can break this build.
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
cd "$(dirname "$0")/.."
cpu=${1:-}
case $cpu in
  powerpc) target=powerpc-unknown-sysv4 dir=rs6000 tm=sysv4.h xm=xm-sysv4.h version="2.7.2 19960412" ;;
  m68k) target=m68k-unknown-aout dir=m68k tm=m68k-aout.h xm=xm-m68k.h version=2.8.1 ;;
  *) echo "usage: build-gcc.sh powerpc|m68k"; exit 2 ;;
esac
here=$PWD/compiler out=$PWD/build/gcc-$cpu
for c in powerpc m68k; do
  [ -f "$here/gcc-$c/gcc/toplev.c" ] || git submodule update --init --depth 1 --filter=blob:none "compiler/gcc-$c"
done
stamp=$(cat "$here/gcc-$cpu.patch" "$here/xm-host.h" "$here/build-gcc.sh" | cksum)
if [ "$(cat "$out/stamp" 2> /dev/null)" != "$stamp" ]; then
  mkdir -p "$out"
  [ ! -e "$out/gcc" ] || mv "$out/gcc" "$out/old.$(date +%s)"
  cp -R "$here/gcc-$cpu/gcc" "$out/gcc"
  cd "$out/gcc"
  # The history of 1996 does not have these files. The 2.8.1 release does.
  [ $cpu = m68k ] || (cd "$here/gcc-m68k/gcc" && cp c-gperf.h obstack.c obstack.h gstab.h stab.def "$out/gcc/")
  patch -s -p1 -d .. < "$here/gcc-$cpu.patch"
  touch c-gperf.h
  echo "char *version_string = \"$version\";" > version.c
  printf '#!/bin/sh\ncmp -s "$1" "$2" || cp "$1" "$2"\n' > move-if-change
  chmod +x move-if-change
  cp "$here/xm-host.h" config/
  # The assert.h of GCC needs libgcc.
  echo '#include_next <assert.h>' > assert.h
  echo '#include "xm-host.h"' | tee config.h > hconfig.h
  echo "#include \"$dir/$xm\"" > tconfig.h
  echo "#include \"$dir/$tm\"" > tm.h
  [ $cpu = powerpc ] || echo '#include "libgloss.h"' >> tm.h
  : > options.h
  : > specs.h
  sed -E 's/@[A-Za-z0-9_]+@//g' Makefile.in > cc1.mk
  echo "$stamp" > "$out/stamp"
fi
cd "$out/gcc"
flags="-std=gnu89 -O1 -fno-strict-aliasing -fwrapv -w -Wno-implicit-int -Wno-implicit-function-declaration -Wno-int-conversion -Wno-return-mismatch -Wno-incompatible-pointer-types"
make -j8 -f cc1.mk cc1 CC=cc CFLAGS="$flags -DYYTOKENTYPE" BISON="bison -y" CROSS=-DCROSS_COMPILE srcdir=. target=$target \
  out_file=config/$dir/$dir.c out_object_file=$dir.o md_file=config/$dir/$dir.md \
  tm_file=config/$dir/$tm host_xm_file=config/xm-host.h build_xm_file=config/xm-host.h \
  lang_specs_files= lang_options_files= > ../make.log 2>&1 ||
  { grep -nE "error|Undefined|\*\*\*" ../make.log | head; echo "The log is $out/make.log."; exit 1; }
cp cc1 ../cc1
echo "build/gcc-$cpu/cc1: GCC $version for $target"
