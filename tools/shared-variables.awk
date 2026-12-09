# Reads `objdump -h -t` of the core's object files, as the C locale prints it,
# and fails if any of them holds a variable that is not constant, or if the
# sections and symbols of all `expected` of them were not seen.
#
# Such a variable lies in a data or bss section that is not empty, under any
# of the names a compiler gives one of its own accord: plain, small (.sdata),
# large (.ldata) or thread-local (.tdata) in ELF, and in Mach-O __data, __bss,
# __common and the two __thread ones. A global with no initialiser may instead
# be a common symbol, which lies in no section and is shown as *COM*. A
# constant lies elsewhere, or, where it holds addresses the loader fills in,
# in .data.rel.ro, which no run writes.

function writable(section) {
  if (section ~ /^__(data|bss|common|thread_data|thread_bss)$/) return 1
  if (section !~ /^\.[slt]?(data|bss)$/ && section !~ /^\.[slt]?(data|bss)\./) return 0
  return section !~ /^\.data\.rel\.ro$/ && section !~ /^\.data\.rel\.ro\./
}

function refuse(what) {
  print object " holds " what ": machines in one process would share it"
  refused = 1
}

/file format/ { object = $1; sub(/:$/, "", object); shown++ }
/^Sections:/ { in_sections = 1 }
in_sections && $1 == "Idx" && $2 == "Name" && $3 == "Size" { section_tables++ }
/^SYMBOL TABLE:/ { in_sections = 0; symbol_tables++ }

in_sections && writable($2) && $3 !~ /^0+$/ { refuse("a variable that is not const, in " $2) }
/\*COM\*/ { refuse("a global with no initialiser, as a common symbol (*COM*)") }

END {
  if (refused) {
    print "declare the variable itself const (a table of pointers needs *const), or move it into its chip's or machine's structure; objdump -t on the object names it beside that section"
  }
  seen = shown
  if (section_tables < seen) seen = section_tables
  if (symbol_tables < seen) seen = symbol_tables
  if (seen != expected) {
    print "objdump showed the sections and symbols of " seen + 0 " of " expected " object files, so not all of the core's variables were looked at; make OBJDUMP=<program> names another objdump"
  }
  if (refused || seen != expected) exit 1
}
