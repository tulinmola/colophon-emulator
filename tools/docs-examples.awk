# Reads the pages under docs/ and writes their C examples out as one C file,
# each a function of its own after test/docs_examples.h, for the compiler to
# check and never to run. A #line before each sends the compiler's complaint
# to the page and the line the example stands on.

BEGIN { print "#include \"docs_examples.h\"" }

/^```c$/ {
  in_example = 1
  print "void example_" ++examples "(void) {"
  print "#line " FNR + 1 " \"" FILENAME "\""
  next
}

/^```/ && in_example {
  in_example = 0
  print "}"
  next
}

in_example { print }
