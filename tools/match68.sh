#!/bin/bash
# match68.sh [-a] sound|net [<name or address>]: links a 68000 program and prints the instructions that differ from the ROM (ROM on the left).
# Without a name, it prints all functions that differ. With a name, -a prints the equal instructions too.
cd "$(dirname "$0")/.." || exit 1
only=--suppress-common-lines
[ "$1" = -a ] && { only=; shift; }
case $1 in
  sound) base=0x600000 end=0x603b22 rom=rom/sound.bin ;;
  net) base=0 end=0x2820 rom=rom/net68k.bin ;;
  *) echo "usage: match68.sh [-a] sound|net [<name or address>]"; exit 2 ;;
esac
names=config/symbols68/$1.tsv w=build/m68k/$1 t=build/toolchain/m68k-elf/bin/m68k-elf
mkdir -p build/m68k
./lamach link68 "$1" > "$w.txt"; good=$?
[ -s "$w/program.bin" ] || { cat "$w.txt"; exit 1; }
name=$(awk -F'\t' -v a="$2" 'a && substr($1, length($1) - 7) == a { print $2 }' "$names")
name=${name:-$2}
$t-nm -n "$w/program.elf" > "$w/labels.txt"
lines() { # 0 for the ROM or 1 for our program, image file
  $t-objdump -D -z -b binary -m m68k:68000 --adjust-vma=$base --start-address=$base --stop-address=$end "$2" | sed -n '8,$p' |
    awk -v names="$names" -v labels="$w/labels.txt" -v ours="$1" -v only="$name" -f tools/match68.awk "$names" "$w/labels.txt" -
}
lines 0 "$rom" > "$w/rom.txt"
lines 1 "$w/program.bin" > "$w/ours.txt"
[ -s "$w/rom.txt" ] || { echo "$1 has no function $name"; exit 2; }
if [ -z "$name" ]; then
  diff -y -W 110 -t "$w/rom.txt" "$w/ours.txt" | awk '/^== /{h = $0; next} substr($0, 54, 3) ~ /[<>|]/ {if (h) print h; h = ""; print}'
  cat "$w.txt"; exit $good
fi
grep "^$1: $name has no source" "$w.txt" && exit 1
if cmp -s "$w/rom.txt" "$w/ours.txt"; then
  [ -z "$only" ] && cat "$w/rom.txt"
  echo "$1 $name: equal, $(($(wc -l < "$w/rom.txt") - 1)) instructions"
else
  diff -y -W 110 -t $only "$w/rom.txt" "$w/ours.txt"; exit 1
fi
