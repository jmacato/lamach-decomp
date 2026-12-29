#!/bin/bash
# verify-split.sh: splits the programs again into build/split, assembles the files, links them, and compares the images with the ROM.
cd "$(dirname "$0")/.." || exit 1
s=build/split bad=0
./lamach split $s || exit 1
# image, folder of the tools, options of the assembler, file with the original, its offset and size
while read -r image tools options file offset size; do
  t=build/toolchain/$tools/bin/$tools
  mkdir -p "$s/obj/$image"
  ls "$s/asm/$image" | sed 's/\.s$//' | T=$t IMAGE=$image S=$s OPTIONS=${options//,/ } xargs -P 8 -n 40 bash -c '
    for f; do $T-as $OPTIONS -o "$S/obj/$IMAGE/$f.o" "$S/asm/$IMAGE/$f.s" || exit 255; done' _ || exit 1
  $t-ld -T "$s/$image.ld" -e 0 -o "$s/$image.elf" 2> "$s/$image.log" || { cat "$s/$image.log"; exit 1; }
  $t-objcopy -O binary -j .text "$s/$image.elf" "$s/$image.bin" || exit 1
  if tail -c +$((offset + 1)) "rom/$file" | head -c $((size)) | cmp - "$s/$image.bin"; then
    echo "$image: $((size)) bytes equal"
  else
    bad=1
  fi
done <<END
net m68k-elf -m68000,--register-prefix-optional net68k.bin 0 0x2820
sound m68k-elf -m68000,--register-prefix-optional sound.bin 0 0x80000
main powerpc-eabi -mregnames,-m603 crom.bin 0 0xC6710
boot powerpc-eabi -mregnames,-m603 crom.bin 0x700000 0x2000
END
cmp $s/functions.tsv config/functions.tsv || { echo "If the new list is correct, copy $s/functions.tsv to config/functions.tsv."; bad=1; }
[ $bad = 0 ] && echo "split: PASS" || { echo "split: FAIL"; exit 1; }
