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

# Constructs

printf 'subroutine s\ndo i=1,2\nx=1\n' > open.f90
printf '      subroutine s\n      do i=1,2\n      x=1\n' > open.f
for ext in f90 f
do
  expect_error "unclosed constructs in .$ext file" "Malformed Fortran program" -o o.xml open.$ext
done

cat > select.f90 << 'EOF'
subroutine s (x)
class (*) :: x
select type (x)
type is (integer)
i = 1
class is (t)
i = 2
class default
i = 3
end select
end subroutine
EOF
expect_ok "SELECT TYPE" -construct-tag -o select.xml select.f90
[ "$(grep -c '<selecttype-block><class-is-stmt>' select.xml)" = 2 ]
report $? "CLASS IS and CLASS DEFAULT open a block"

# -keep-going

# text file.xml : text without tags
text ()
{
  sed -e 's/<[^>]*>//g' -e 's/&lt;/</g' -e 's/&gt;/>/g' -e 's/&quot;/"/g' -e 's/&amp;/\&/g' "$1"
}

cat > broken.f90 << 'EOF'
module m
contains
subroutine a (x)
  if (x > 0) then
    do i = 1, &
      ! comment
      & 1_+2
      call foo (x, 'a;b' ; y = 2
    end do
  x = 3
end subroutine a
subroutine b (x
  end if
  x = 1
end
subroutine c (x)
!$omp parallel do private (
  do i = 1, 2
  enddo
end subroutine c
end module m
EOF

expect_error "errors stop the parse" "Expected either" -openmp -o k.xml broken.f90
expect_ok "-keep-going" -keep-going -openmp -construct-tag -o k.xml broken.f90
grep -q '^broken.f90:5: Expected either' out.log
report $? "-keep-going : errors are printed with their location"
grep -q '^broken.f90:11: Missing end of if-then-stmt' out.log
report $? "-keep-going : missing END IF is reported"
[ "$(grep -o '<broken-stmt>' k.xml | wc -l)" = 4 ] && [ "$(grep -o '<broken-openmp>' k.xml | wc -l)" = 1 ]
report $? "-keep-going : statements with errors are tagged as broken"
[ "$(grep -o '<end-subroutine-stmt>' k.xml | wc -l)" = 3 ]
report $? "-keep-going : the end of the file is parsed"
text k.xml | cmp -s - <(cat broken.f90; echo)
report $? "-keep-going : the source code is recovered"

for f in a.f90 select.f90
do
  "$fxtran" -construct-tag -o k1.xml $f && "$fxtran" -construct-tag -keep-going -o k2.xml $f && cmp -s k1.xml k2.xml
  report $? "-keep-going : same result when there is no error ($f)"
done

# Macros defined on the command line do not change the position of the lines
echo 'y = 2' > inc1.h
printf 'v = 3\n#include "inc1.h"\nu = 4\n' > inc2.h
cat > defs.F90 << 'EOF'
program p
#include "inc1.h"
x = __LINE__
#ifdef UNKNOWN
z = 1
#endif
#include "inc2.h"
include 'inc1.h'
#include "missing.h"
end program p
EOF

# without_links file : links between macros and their expansion are addresses
without_links ()
{
  sed 's/"0x[0-9a-f]*"/""/g' "$1"
}

"$fxtran" -o d0.xml defs.F90 > d0.log 2>&1
report $? "#include"
[ "$(grep -o '<file ' d0.xml | wc -l)" = 5 ] && grep -q '<l>3</l>' d0.xml
report $? "#include : files are included"
for o in "-DA=1" "-DA=1 -DB=2 -DC" "-UA" "-DA -UA"
do
  "$fxtran" $o -o d1.xml defs.F90 > d1.log 2>&1 && cmp -s <(without_links d0.xml) <(without_links d1.xml)
  report $? "$o does not change the result with #include"
  grep -q '^defs.F90:9: error: missing.h' d1.log
  report $? "$o does not change the line of cpp messages"
done

# Missing include files
expect_ok "missing files are not an error by default" -o m.xml defs.F90
rm -f m.xml
expect_error "-check-include : missing file" "Cannot read 1 included file" -check-include -o m.xml defs.F90
grep -q '^defs.F90:9: error: missing.h' out.log && [ ! -e m.xml ]
report $? "-check-include : the missing file is printed, and there is no output"
expect_ok "-check-include with -no-include" -check-include -no-include -o m.xml defs.F90
grep -v missing.h defs.F90 > found.F90
"$fxtran" -o m0.xml found.F90 > /dev/null 2>&1 && "$fxtran" -check-include -o m1.xml found.F90 > /dev/null 2>&1 &&
  cmp -s <(without_links m0.xml) <(without_links m1.xml)
report $? "-check-include : same result when all the files are found"
printf 'program p\n#include "no1.h"\ninclude "no2.h"\n#include "inc3.h"\nend\n' > several.F90
echo '#include "no3.h"' > inc3.h
expect_error "-check-include : several missing files" "Cannot read 3 included file" -check-include -o m.xml several.F90

# The text removed by the preprocessor is kept in <cpp-section>
# source_text file : source code, without the expansion of macros
source_text ()
{
  sed 's/<cpp ref="[^"]*">\(<[^>]*>\)*[^<]*\(<[^>]*>\)*<\/cpp>//g; s/<[^>]*>//g; s/&lt;/</g; s/&gt;/>/g; s/&quot;/"/g; s/&amp;/\&/g' "$1"
}

# expect_source description file : the source code is recovered
expect_source ()
{
  "$fxtran" -no-include -o s.xml "$2" > out.log 2>&1 && source_text s.xml | cmp -s - <(cat "$2"; echo)
  report $? "source recovered : $1"
}

cat > defs.txt << 'EOF'
#define EMPTY
#define NOTHING(x)
#define A 1
#define F(x) x
#define Z() 7
#define PREFIX recursive
EOF

{
  cat defs.txt
  printf '%s\n' 'program p' '! one \' '! two \  ' '! three' 'x = A + \' ' 2 + A' 'end'
} > r1.F90
expect_source "lines ending with a backslash" r1.F90
grep -q '^! two' <(source_text s.xml) && [ "$(grep -c 'two' s.xml)" = 1 ]
report $? "lines ending with a backslash are printed once"

{
  cat defs.txt
  printf '%s\n' 'program p' 'x = 1 /* one */ + A /* two */' '/* a' ' b */ y = 2 /* c' ' d */ + A' 'z = F /* e */ (2 /* f */) + A' 'end'
} > r2.F90
expect_source "C comments" r2.F90
[ "$(grep -o '<cpp-section [^>]*>A</cpp-section>' s.xml | wc -l)" = 3 ]
report $? "macros after a C comment have the right source text"

{
  cat defs.txt
  printf '%s\n' 'PREFIX subroutine s' 'EMPTY x = 1' 'NOTHING (2) y = EMPTY 2 EMPTY' 'NOTHING (3)' 'z = Z () + Z()' 'end'
} > r3.F90
expect_source "macros with an empty expansion" r3.F90

{
  cat defs.txt
  printf '%s\n' '! uses F' 'x = A' '#if F(1) == 2' 'y = 1' '#endif' 'z = F' 'end'
} > r4.F90
expect_source "function-like macro without arguments at the end of a line" r4.F90

printf '#ifdef UNKNOWN\n! no code\n#endif\n' > r5.F90
expect_source "file without code" r5.F90

# Namelists
printf '&NAM\n X = 1, Y = 2 * 3.5, Z = .TRUE., C = "a b" ! comment\n/\n' > n1.nml
expect_ok "namelist" -namelist -o n.xml n1.nml
text n.xml | cmp -s - <(cat n1.nml; echo)
report $? "namelist : source recovered"
: > n2.nml
expect_ok "empty namelist file" -namelist -o n.xml n2.nml
printf '\n  ! comment\n' > n3.nml
expect_ok "namelist file with only a comment" -namelist -o n.xml n3.nml
printf '&NAM X = 1' > n4.nml
expect_ok "namelist without end mark" -namelist -o n.xml n4.nml
grep -q '</namelist-block>' n.xml
report $? "namelist without end mark : the block is closed"
printf '&NAM\n X = (1:2)\n/\n' > n5.nml
# Do not let this test fill the memory if the parse does not stop
(ulimit -v 2000000 -t 10 2> /dev/null; expect_error "namelist value which cannot be parsed" "Cannot parse namelist value" -namelist -o n.xml n5.nml; exit $failed) || failed=1

# expect_values description values number_of_items number_of_values
expect_values ()
{
  printf "&NAM\n$2\n/\n" > nv.nml
  "$fxtran" -namelist -o nv.xml nv.nml > out.log 2>&1 \
    && text nv.xml | sed 's/&#013;//g' | cmp -s - <(tr -d '\r' < nv.nml; echo) \
    && [ "$(grep -o '<namelist-item>' nv.xml | wc -l) $(grep -o '<namelist-value>' nv.xml | wc -l)" = "$3 $4" ]
  report $? "namelist values : $1"
}

expect_values "logicals without dots"          'L=T,F, TRUE\nK=FALSE' 2 4
expect_values "lower case logicals"            'L=.true.,.f., t .false.\nK=.T' 2 5
expect_values "items with the names T and F"   'L=T F=F\nT=T,T(2)=F' 4 4
expect_values "values separated by blanks"     'I=1 2\n3 X=1. 2. .5 ! c\n4.' 2 7
expect_values "repeated and null values"       'I=2*,3*1,2* L=2*T' 2 4
expect_values "complex numbers"                'Z=(1.,-2.e0) 2*(1 , 2)' 1 2
expect_values "infinity, not a number"         'X=Inf,-infinity nan' 1 3
expect_values "lower case exponents"           'X=1.e3,-2.d-1' 1 2
expect_values "names in the first column"      'I=1\nX%%Y=2\nL(1)=T' 3 3
expect_values "DOS line endings"               'I=1\r\nK=2\r\nL=T\r' 3 3

exit $failed
