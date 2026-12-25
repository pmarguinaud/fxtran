#!/bin/bash
#
# Command line and error handling of fxtran: unusual arguments and input must
# give a clean error (status 1 to 125) or a correct result, never a crash.
#
# Usage: FXTRAN=path/to/fxtran ./robustness.sh

fxtran=$(readlink -f "${FXTRAN:-../../bin/fxtran}")
[ -x "$fxtran" ] || { echo "Cannot find fxtran"; exit 1; }

tmp=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp"' EXIT
cd "$tmp" || exit 1

failed=0

report ()
{
  if [ "$1" = 0 ]
  then
    echo "ok     : $2"
  else
    echo "FAILED : $2"
    failed=1
  fi
}

# expect_error description message arguments... : clean error with this message
expect_error ()
{
  local what="$1" msg="$2" rc
  shift 2
  "$fxtran" "$@" > out.log 2>&1
  rc=$?
  [ $rc -gt 0 ] && [ $rc -lt 126 ] && grep -aqF -- "$msg" out.log
  report $? "$what"
}

# expect_ok description arguments...
expect_ok ()
{
  local what="$1"
  shift
  "$fxtran" "$@" > out.log 2>&1
  report $? "$what"
}

repeat () { printf "%*s" "$2" "" | sed "s/ /$1/g"; }

printf 'program p\nx = a+b ! c\nend program\n' > a.f90

# Arguments

cp a.f90 b.f90
expect_error "second file name is rejected" "Unexpected argument" a.f90 b.f90
cmp -s a.f90 b.f90; report $? "second file is not overwritten"
expect_error "unknown option after the file" "Unknown option" a.f90 -openmpp
[ ! -e ./-openmpp ]; report $? "unknown option does not create a file"
expect_error "unknown option before the file" "Unknown option" -openmpp a.f90

printf 'program p\n!$foo bar\nend\n' > d.f90
for opt in -canonic -strip "-directive foo"
do
  "$fxtran" $opt -o first.xml d.f90 && "$fxtran" -o last.xml d.f90 $opt && cmp -s first.xml last.xml
  report $? "$opt : same result in first and last position"
done
grep -q '<foo-directive>' last.xml; report $? "-directive in last position is used"

# Finite stack limit

(ulimit -Ss 8192 && ulimit -Hs 65536 && "$fxtran" -o stack.xml a.f90) > out.log 2>&1
report $? "finite hard limit of the stack"

# Output errors

if [ -w /dev/full ]
then
  expect_error "write error to a file" "Cannot write" -o /dev/full a.f90
  "$fxtran" -o - a.f90 > /dev/full 2> out.log
  [ $? -ne 0 ]; report $? "write error to the standard output"
fi

# Unusual input

long=$(repeat d 400)
expect_ok "long include directory" -I $long -o i.xml a.f90

for ext in f90 F90
do
  : > empty.$ext
  expect_ok "empty .$ext file" -o e.xml empty.$ext
done

printf "include '%s'\nend\n" "$(repeat a 200)/$(repeat b 200)" > inc.f90
expect_error "long include name" "Cannot find included file" -line-length 0 -o i.xml inc.f90
printf "include '%s'\nend\n" "$(repeat a 3000)" > inc.f90
expect_error "include name longer than the error message" "Cannot find included file" -line-length 0 -o i.xml inc.f90

printf 'program p\nx = (1%s\nend\n' "$(repeat +a 1500)" > long.f90
expect_error "error in a long statement" "Unbalanced parens" -line-length 0 -o l.xml long.f90

{
  echo "program p"
  for i in $(seq 1100); do echo "block"; done
  for i in $(seq 1100); do echo "end block"; done
  echo "end program"
} > nested.f90
expect_error "too many nested constructs" "Exceeded number of nested constructs" -o n.xml nested.f90

printf 'program p\nx=1&\n' > amp.f90
expect_error "continuation at the end of the file" "End of file" -o m.xml amp.f90

printf 'program p\nif (a)\nend\n' > if.f90
expect_error "IF without statement" "Expected statement" -o f.xml if.f90
printf 'program p\nif (a) ! flush\nend\n' > if.f90
expect_error "IF followed by a comment" "Expected statement" -o f.xml if.f90

printf '\0program p\nend\n' > nul.f90
expect_error "file starting with NUL" "not a text file" -o u.xml nul.f90

mkdir dir.f90
expect_error "directory" "is not a file" -o r.xml dir.f90

if [ "$(id -u)" != 0 ]
then
  cp a.f90 secret.f90 && chmod 000 secret.f90
  expect_error "unreadable file" "Cannot open file" -o s.xml secret.f90
fi

exit $failed
