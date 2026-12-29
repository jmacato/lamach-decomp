# Reads the names of a 68000 program, the labels of the linked program and a disassembly. Prints the instructions of each function, with names in place of addresses.
function value(h, n, k) { h = tolower(h); n = 0; for (k = 1; k <= length(h); k++) n = n * 16 + index("0123456789abcdef", substr(h, k, 1)) - 1; return n }
BEGIN { FS = "\t" }
FILENAME == names { if ($1 !~ /^#/) name[substr($1, length($1) - 7)] = $2; next }
FILENAME == labels {
  split($0, f, " ")
  if (f[2] != "A" && f[3] ~ /^_(fn|loc|dat)_[0-9A-F]+$/) {
    h = substr(f[3], length(f[3]) - 7)
    start[ours ? value(f[1]) : value(h)] = (h in name) ? name[h] : h
  }
  next
}
{
  h = $1; gsub(/[ :]/, "", h)
  if (h !~ /^[0-9a-f]+$/ || NF < 3) next
  a = value(h)
  if (a in start) { here = !only || start[a] == only; if (here) print "== " start[a] }
  if (!here) next
  t = $3
  if (match(t, /0x[0-9a-f]+$/) && t ~ /^(b|db|j|lea|pea|mov)/ && t !~ /^(bset|bclr|btst|bchg)/) {
    v = value(substr(t, RSTART + 2)); p = substr(t, 1, RSTART - 1)
    if (v in start) t = p start[v]; else if (t ~ /^(b|db)/) t = p "."
  }
  if (match(t, /pc@\(0x[0-9a-f]+/)) {
    v = value(substr(t, RSTART + 6, RLENGTH - 6))
    if (v in start) t = substr(t, 1, RSTART + 3) start[v] substr(t, RSTART + RLENGTH)
  }
  print "   " t
}
