#!/bin/bash
#
# Command line and error handling of fxtran: unusual arguments and input must
# give a clean error (status 1 to 125) or a correct result, never a crash.
#
# Usage: FXTRAN=path/to/fxtran ./robustness.sh

fxtran=$(readlink -f "${FXTRAN:-../../build/bin/fxtran}")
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
  [ $rc -gt 0 ] && [ $rc -lt 126 ] && grep -aqF -- "$msg" out.log && ! grep -aq 'Sanitizer' out.log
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
expect_error "option given twice, then an error" "Cannot find file" -o t1.xml -o t2.xml none.f90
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
  [ $? -ne 0 ] && ! grep -q 'Sanitizer' out.log; report $? "write error to the standard output"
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

# In fixed form with long lines, the `&' in column 73 is not ignored
printf '      COMMON /A/                                                        &\n     &X(3), Y\n      END\n' > common.F
expect_ok "COMMON with a character in column 73" -o o.xml common.F
expect_error "COMMON without a name, fixed form" "Not a valid identifier" -line-length 100 -o o.xml common.F
for stmt in "common /a/ %b" "common /a/ b /c/ %d" "namelist /n/ %b" "common // %b"
do
  printf 'subroutine s\n%s\nend\n' "${stmt//%/%%}" > noname.f90
  expect_error "$stmt" "noname.f90:2:$((${#stmt}-1)): Not a valid identifier" -o o.xml noname.f90
done

# After a long statement, the memory which precedes the name is not zero
{
  printf 'subroutine s\nx = 1'
  for i in $(seq 200); do printf ' + abcdef(%d) &\n' $i; done
  printf ' + 1\ncommon /a/ %%b\nend\n'
} > noname.f90
expect_error "COMMON without a name after a long statement" "Not a valid identifier" -o o.xml noname.f90

for stmt in "associate" "associate a" "associate a, b" "l: associate"
do
  printf 'subroutine s\n%s\nend associate\nend\n' "$stmt" > associate.f90
  expect_error "$stmt" "Expected \`('" -o o.xml associate.f90
done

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
grep -q '^broken.f90:7:9: Expected either' out.log
report $? "-keep-going : errors are printed with their location"
grep -q '^broken.f90:11:1: Missing end of if-then-stmt' out.log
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

# An included file is searched in the directory of the file which includes it, in the include directories, and then in the
# current directory; the main file is not searched
mkdir -p src/deep inc
echo 'x = 1' > src/where.h; echo 'x = 2' > inc/where.h; echo 'x = 3' > where.h
echo 'x = 2' > inc/where2.h; echo 'x = 3' > where2.h; echo 'x = 3' > where3.h
echo 'x = 4' > src/deep/where4.h; echo 'include "where4.h"' > src/deep/deep.h
printf 'include "where.h"\ninclude "where2.h"\ninclude "where3.h"\ninclude "deep/deep.h"\nend\n' > src/where.f90
cp src/where.f90 src/where.F90
for f in src/where.f90 src/where.F90
do
  "$fxtran" -check-include -I inc -o w.xml $f > out.log 2>&1 && [ "$(grep -o '<l>.</l>' w.xml | tr -dc 0-9)" = 1234 ]
  report $? "INCLUDE : order of the directories ($f)"
done
printf 'main = 1\nend\n' > main.f90; printf 'other = 1\nend\n' > inc/main.f90
"$fxtran" -I inc -o w.xml main.f90 && grep -q '<n>main</n>' w.xml
report $? "the main file is not searched in the include directories"

# The text removed by the preprocessor is kept in <cpp-section>
# source_text file : source code, without the expansion of macros
source_text ()
{
  sed 's/<cpp ref="[^"]*">\(<[^>]*>\)*[^<]*\(<[^>]*>\)*<\/cpp>//g; s/<[^>]*>//g; s/&lt;/</g; s/&gt;/>/g; s/&quot;/"/g; s/&#009;/\t/g; s/&amp;/\&/g' "$1"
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
# Not too much memory; a build with AddressSanitizer cannot start with this limit
limit ()
{
  ulimit -t 10
  (ulimit -v 2000000 && "$fxtran" -version) > /dev/null 2>&1 && ulimit -v 2000000
}

(limit; expect_error "namelist value which cannot be parsed" "Cannot parse namelist value" -namelist -o n.xml n5.nml; exit $failed) || failed=1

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

# The directories of -I were not fully initialised: crash, depending on the content of the memory
mkdir -p incdir
printf 'x = 1\n' > incdir/dir.h
printf 'program p\n#include "dir.h"\nend\n' > dir.F90
MALLOC_PERTURB_=165 "$fxtran" -Iincdir -o e.xml dir.F90 > out.log 2>&1 && grep -q '<n>x</n>' e.xml
report $? "file found in a directory of -I"

# Encoding of the source code
#   \303\251 = e acute in UTF-8, \351 in Latin-1 ; \342\202\254 = euro ; \357\273\277 = byte order mark

# expect_xml description text option ... file : the XML contains the text
expect_xml ()
{
  local description=$1 xml=$2
  shift 2
  "$fxtran" -no-cpp -o e.xml "$@" > out.log 2>&1 && grep -qF -- "$xml" e.xml && ! LC_ALL=C grep -q '[^ -~	]' e.xml
  report $? "$description"
}

printf 'program p\n! caf\303\251 5 \342\202\254\nend\n' > c8.F90
printf 'program p\n! caf\351\nend\n'                    > c1.F90

expect_xml "encoding : UTF-8 file, -encoding utf-8"            '<C>! caf&#233; 5 &#8364;</C>'          -encoding utf-8 c8.F90
expect_xml "encoding : UTF-8 file, -encoding auto"             '<C>! caf&#233; 5 &#8364;</C>'          -encoding auto  c8.F90
expect_xml "encoding : UTF-8 file, name of the encoding"       '<file name="c8.F90" encoding="UTF-8">' -encoding auto  c8.F90
expect_xml "encoding : Latin-1 file, default"                  '<C>! caf&#233;</C>'                    c1.F90
expect_xml "encoding : Latin-1 file, default, no attribute"    '<file name="c1.F90">'                  c1.F90
expect_xml "encoding : Latin-1 file, -encoding auto"           '<C>! caf&#233;</C>'                    -encoding auto c1.F90
expect_xml "encoding : Latin-1 file, name of the encoding"     '<file name="c1.F90" encoding="ISO-8859-1">' -encoding auto c1.F90
expect_xml "encoding : UTF-8 file, default: one character for each byte" '<C>! caf&#195;&#169; 5 &#226;&#130;&#172;</C>' c8.F90

expect_error "invalid UTF-8"                  "\`c1.F90' is not valid UTF-8 (line 2)" -encoding utf-8 -no-cpp c1.F90
expect_error "invalid UTF-8, with cpp"        "\`c1.F90' is not valid UTF-8 (line 2)" -encoding utf-8 c1.F90
expect_error "unknown encoding"               "Unknown encoding"                      -encoding ebcdic c1.F90

# Byte order mark
printf '\357\273\277program p\nend\n' > bom.F90
expect_xml "encoding : byte order mark" '&#65279;<program-stmt>' bom.F90
printf '\357\273\277#define N 3\ninteger x (N)\nend\n' > bomcpp.F90
"$fxtran" -o e.xml bomcpp.F90 && grep -q '<l>3</l></cpp>' e.xml && grep -qF '>&#65279;<unseen>#define' e.xml
report $? "encoding : byte order mark, then a directive"

# Each file has its encoding
printf '! caf\351\ny = 1\n'                                                    > inc1.h
printf 'program p\n! caf\303\251\n#include "inc1.h"\nx = "\342\202\254"\nend\n' > mix.F90
"$fxtran" -encoding auto -o e.xml mix.F90 && [ "$(grep -c 'caf&#233;' e.xml)" = 2 ] \
  && grep -q 'mix.F90" encoding="UTF-8"' e.xml && grep -q 'inc1.h" encoding="ISO-8859-1"' e.xml && grep -q '&#8364;' e.xml
report $? "encoding : UTF-8 file including a Latin-1 file"
expect_error "invalid UTF-8 in an included file" "inc1.h' is not valid UTF-8 (line 1)" -encoding utf-8 mix.F90

# Latin-1 name of an included file
name=$(printf 'inc\351.h')
if printf 'z = 1\n' > "$name" 2> /dev/null
then
  printf 'program p\n#include "inc\351.h"\nend\n' > name.F90
  printf "program p\ninclude 'inc\351.h'\nend\n" > name.f90
  for f in name.F90 name.f90
  do
    "$fxtran" -check-include -o e.xml $f > out.log 2>&1 && grep -q 'name="[^"]*inc&#233;.h"' e.xml && grep -q '<n>z</n>' e.xml
    report $? "encoding : Latin-1 name of an included file ($f)"
  done
fi

# Macros with accented text
printf '#define M "\303\251\342\202\254"\n#define F(x) (x//"\303\251")\nx = "\303\251" /* \303\251 */ // M // F("\342\202\254") ! \303\251\nend\n' > mac.F90
"$fxtran" -encoding utf-8 -no-include -o e.xml mac.F90 && [ "$(grep -o '&#233;' e.xml | wc -l)" = 7 ] \
  && [ "$(grep -o '&#8364;' e.xml | wc -l)" = 4 ] && ! grep -q '&#195;' e.xml
report $? "encoding : macros with accented text"

# The length of lines is in characters
e130=$(printf '\303\251%.0s' $(seq 70))
printf 'x = "%s"\nend\n' "$e130" > long.F90
expect_xml "encoding : 70 accented letters fit in a line" '</string-E>' -encoding utf-8 long.F90
a127=$(printf 'a%.0s' $(seq 126))
printf 'x = "%s\303\251"\nend\n'  "$a127" > l132.F90   # the quote is in column 133
expect_error "character 132 is accented, and 133 is a quote" "l132.F90:1:134: Unterminated character constant" -encoding utf-8 -no-cpp l132.F90
printf 'x = "%s\303\251"\nend\n'  "${a127#a}" > l132.F90
expect_xml "encoding : character 131 is accented, and 132 is a quote" 'a&#233;&quot;</S>' -encoding utf-8 l132.F90
a70=$(printf 'a%.0s' $(seq 59))
printf '      X = "%s\303\251"\303\251\303\251\n      END\n' "$a70" > l72.F
expect_xml "encoding : fixed form, characters after column 72" 'a&#233;&quot;</S></string-E></E-2></a-stmt><rm>&#233;&#233;</rm>' -encoding utf-8 l72.F
printf '      X = 1\n     \303\251  + 2\n      END\n' > l6.F
expect_xml "encoding : fixed form, accented character in column 6" '<cnt>&#233;</cnt>' -encoding utf-8 l6.F

# Position of errors
printf 'x = "\303\251\303\251\303\251" + 1_+2\nend\n' > pos8.f90
printf 'x = "eee" + 1_+2\nend\n'                      > pos1.f90
"$fxtran" -encoding utf-8 -o e.xml pos8.f90 2> pos8.log ; "$fxtran" -o e.xml pos1.f90 2> pos1.log
[ -s pos1.log ] && cmp -s <(grep '^ *^' pos8.log) <(grep '^ *^' pos1.log)
report $? "encoding : position of an error after accented letters"

# Names of files, values of macros
printf 'program p\nend\n' > 'a&b.F90'
expect_xml "special characters in a file name" '<file name="a&amp;b.F90">' 'a&b.F90'
printf 'x = NAME\nend\n' > d.F90
"$fxtran" "-DNAME=\"$(printf '\303\251')\"" -o e.xml d.F90 && grep -q '<S>&quot;&#233;&quot;</S>' e.xml
report $? "encoding : -D with an accented letter"

# Namelists
printf '\357\273\277&NAM\n C = "\303\251\342\202\254", X = 1 ! \303\251\n/\n' > n8.nml
expect_xml "namelist" '&#233;&#8364;' -namelist n8.nml

# Position of errors in the source code

printf 'x = 1\n  y = 1_+2\n' > pos.inc
printf 'program p\ninclude "pos.inc"\nend\n' > pos1.F90
expect_error "position : included file" "pos.inc:2:7: Expected either" pos1.F90
printf '#define N 3\nprogram p\n/* one\n two */ x = N + N + 1 &\n  & + (N * 1_+2)\nend\n' > pos2.F90
expect_error "position : preprocessed lines" "pos2.F90:5:7: Expected either" pos2.F90
printf 'x = 1\ny = "abc\nend\n' > pos3.F90
expect_error "position : unterminated string" "pos3.F90:2:9: Unterminated character constant" pos3.F90
printf 'x = 1\nif (a) then\n  x = 2\nend\n' > pos4.F90
expect_error "position : first characters of a statement" "pos4.F90:4:1: Unexpected statement" pos4.F90
printf '      X = 1\nC\n      Y = 1_+2\n      END\n' > pos5.F
expect_error "position : fixed form" "pos5.F:3:11: Expected either" pos5.F
printf '&N\n X = 1,\n Y = (1:2)\n/\n' > pos6.nml
expect_error "position : namelist" "pos6.nml:3:" -namelist pos6.nml
printf 'include "none.inc"\nend\n' > pos7.f90
expect_error "position : included file not found" "pos7.f90:1: Cannot find included file" pos7.f90
expect_error "file not found" "Cannot find file" none.f90
{ printf 'x = "'; repeat a 3000; printf '" + 1_+2\n'; repeat ' ' 3000; printf 'end\n'; } > pos9.f90
expect_error "position : long lines" "pos9.f90:1:5: Expected either" -line-length 9999 pos9.f90
printf '      X = 1_+2' > pos10.f
expect_error "position : no newline at the end" "pos10.f:1:11: Expected either" pos10.f

# -gdb : where to stop

(mkdir gdb; cd gdb; "$fxtran" -gdb -o x.xml ../a.f90 && [ ! -e main.gdb ] || exit 1
 "$fxtran" -gdb -o x.xml ../pos4.F90 2> /dev/null
 grep -q '^start .*pos4.F90$' main.gdb && grep -q '^b FXTRAN_.*:[0-9]*$' main.gdb)
report $? "-gdb : position of the error in fxtran"

# -form

printf '      X = 1\nC Comment\n      END\n' > form.inc
expect_error "-form : unknown extension" "Unknown source form" form.inc
expect_xml "-form : fixed" '<C>C Comment</C>' -form fixed form.inc
expect_error "-form : unknown form" "Unknown source form" -form f77 form.inc
printf '#define N 3\nx = N\nend\n' > form2.inc
expect_xml "-form : free, without cpp" '<cpp>#define N 3</cpp>' -form FREE form2.inc
"$fxtran" -form free -cpp -o e.xml form2.inc && grep -q '<l>3</l>' e.xml
report $? "-form : free, with cpp"
cp form.inc form.F90
expect_xml "-form : replaces the form of the extension" 'source-form="FIXED" source-width="72"' -form fixed form.F90
cp form2.inc form2.f90
"$fxtran" -cpp -o e.xml form2.f90 && grep -q '<l>3</l>' e.xml
report $? "-cpp with a .f90 file"
expect_error "short file name" "Unknown source form" a

# Links between macros and their expansion are numbered

printf '#define N 3\nx = N + N /* a */ + N\nend\n' > id.F90
"$fxtran" -o id1.xml id.F90 && "$fxtran" -o id2.xml id.F90 && cmp -s id1.xml id2.xml
report $? "same output for each run"
[ "$(grep -o '<cpp-section id="[^"]*"' id1.xml | sort -u | wc -l)" = 4 ] && grep -q '<cpp ref="cpp-1"><l>3</l></cpp><cpp-section id="cpp-1">N</cpp-section>' id1.xml
report $? "macros are numbered"

# Version

"$fxtran" -version > version.log && grep -qx 'fxtran [0-9.]*' version.log
report $? "-version"
expect_xml "version in the XML" " fxtran-version=\"$(sed 's/fxtran //' version.log)\" " a.f90

# Tabs

# expect_tabs description options tabs blanks : the file "tabs" is recovered, and -canonic gives the same thing as
# for the file "blanks", which has no tabs in the code
expect_tabs ()
{
  "$fxtran" $2 -no-cpp -no-include -o t.xml "$3" && source_text t.xml | cmp -s - <(cat "$3"; echo)
  report $? "tabs : $1 : source"
  "$fxtran" $2 -no-cpp -no-include -canonic -o t1.xml "$3" && "$fxtran" $2 -no-cpp -no-include -canonic -o t2.xml "$4" && \
    diff <(sed 's/<file name="[^"]*"//' t1.xml) <(sed 's/<file name="[^"]*"//' t2.xml) > /dev/null
  report $? "tabs : $1 : -canonic"
}

{
  printf '\tprogram\tp\n'
  printf 'c\tComment\twith tabs\n'
  printf '\tinteger\ti,\tj\n'
  printf "\tprint\t*, 'a\tb',\t! Comment\t\n"
  printf "\t1 'c',\n"
  printf "   \t2\t'd\te\n"
  printf "\t3f'\n"
  printf '10\tcontinue\t\n'
  printf '  20\t1 = 1\n' | sed 's/1 = 1/if\t(i\t.eq.\t1)\tgoto\t10/'
  printf '\t\n'
  printf '!$\ti\t=\t2\n'
  printf '!$omp\tparallel\tprivate\t(i)\n'
  printf '!$omp&\tprivate\t(j)\n'
  printf '!$omp\tend\tparallel\n'
  printf '\tinclude\t"x.h"\t\n'
  printf '#\tinclude\t"x.h"\t! Comment\n'
  printf '\tend\n'
} > tabs.f

{
  printf '      program p\n'
  printf 'c Comment\n'
  printf '      integer i, j\n'
  printf "      print *, 'a\tb',\n"
  printf "     1 'c',\n"
  printf "     2 'd\te\n"
  printf "     3f'\n"
  printf '10    continue\n'
  printf '  20  if (i .eq. 1) goto 10\n'
  printf '\n'
  printf '!$    i = 2\n'
  printf '!$omp parallel private (i)\n'
  printf '!$omp&private (j)\n'
  printf '!$omp end parallel\n'
  printf '      include "x.h"\n'
  printf '# include "x.h"\n'
  printf '      end\n'
} > blanks.f

expect_tabs "fixed form" "-openmp" tabs.f blanks.f

{
  printf 'program\tp\n'
  printf '\t! Comment\twith tabs\n'
  printf '\tinteger\t::\ti\t&\t! Comment\t\n'
  printf '\t&\t,\tj\n'
  printf "\tprint\t*,\t'a\tb&\t\n"
  printf "\t&\tc'\n"
  printf '10\tcontinue\t\n'
  printf '\tif\t(i\t.eq.\t1)\tthen\t;\tgoto\t10\n'
  printf '\t\n'
  printf '\tend\tif\n'
  printf '!$\ti\t=\t2\n'
  printf '\t!$omp\tparallel\tprivate\t(i)\t&\n'
  printf '\t!$omp\t&\tprivate\t(j)\n'
  printf '\t!$omp\tend\tparallel\n'
  printf '!$acc\tdata\tcopy\t(i)\n'
  printf '!$acc\tend\tdata\n'
  printf '!$foo\tbar\n'
  printf '\tinclude\t"x.h"\t\n'
  printf '\t#\tinclude\t"x.h"\t! Comment\n'
  printf 'end\tprogram\n'
} > tabs.f90

{
  printf 'program p\n'
  printf ' ! Comment\n'
  printf ' integer :: i &\n'
  printf ' & , j\n'
  printf " print *, 'a\tb&\n"
  printf " &\tc'\n"
  printf '10 continue\n'
  printf ' if (i .eq. 1) then ; goto 10\n'
  printf ' \n'
  printf ' end if\n'
  printf '!$ i = 2\n'
  printf ' !$omp parallel private (i) &\n'
  printf ' !$omp & private (j)\n'
  printf ' !$omp end parallel\n'
  printf '!$acc data copy (i)\n'
  printf '!$acc end data\n'
  printf '!$foo bar\n'
  printf ' include "x.h"\n'
  printf ' # include "x.h"\n'
  printf 'end program\n'
} > blanks.f90

expect_tabs "free form" "-openmp -openacc -directive foo" tabs.f90 blanks.f90
grep -q '<foo>!$FOO</foo> <foo-directive>' t1.xml && grep -q '<omp>!$</omp> <a-stmt>' t1.xml && \
  grep -q '<omp>!$OMP</omp> <parallel-openmp>' t1.xml && grep -q '<acc>!$ACC</acc> <data-openacc>' t1.xml
report $? "tabs : after a sentinel, free form"

printf "\tx = 1 +\n\t1 5\n10\tx = 'a\tb'\n\tend\n" > tab1.f
expect_xml "tabs : continuation in fixed form" '<m>&#009;</m><cnt>1</cnt> <literal-E><l>5</l>' tab1.f
expect_xml "tabs : string in fixed form" "<S>'a&#009;b'</S>" -canonic tab1.f
printf "\tx = 1\n10\t1 x\n\tend\n" > tab2.f
expect_xml "tabs : no continuation after a label" '<broken-stmt>1 x</broken-stmt>' tab2.f
printf "\tx = 'a\n\tb'\n\tend\n" > tab3.f
expect_error "tabs : unterminated string in fixed form" "tab3.f:2:1: Unterminated string" tab3.f

# The code starts in column 7 after a tab in the margin, and other tabs count for one character
{ printf '\tx =\t'; repeat 0 61; printf '12\n\tend\n'; } > tab4.f
expect_xml "tabs : length of lines in fixed form" "$(repeat 0 61)1</l></literal-E></E-2></a-stmt><rm>2</rm>" tab4.f

# Position of the macros
printf '#define A bb\n#define F(x) (x+1)\n\tA\t=\t"x\ty"\t+ A\n\tb = A +\n\t1 F(\tA )\t+ 2\n\tend\n' > tab5.F
"$fxtran" -o t.xml tab5.F && source_text t.xml | cmp -s - <(cat tab5.F; echo)
report $? "tabs : macros in fixed form"

printf "x = 1\n\t\n \t \ny = 1\nend\n" > tab6.f90
"$fxtran" -strip-linefeed -o t.xml tab6.f90 && ! grep -q '#009' t.xml
report $? "tabs : -strip-linefeed removes empty lines"

# Directives : the same code handles all the sentinels

# expect_line NAME LINE OPTIONS FILE : LINE is a line of the output, without the tags
expect_line ()
{
  local name="$1" line="$2"
  shift 2
  "$fxtran" "$@" -o t.xml && sed -e 's/<[^>]*>//g' -e 's/&amp;/\&/g' t.xml | grep -q -x -F -- "$line"
  report $? "$name"
}

printf 'subroutine s\n!$Foo a (b, &\n!$FOO & c)\nend subroutine\n' > dir1.f90
expect_xml "directives : -directive ignores the case" '<foo>!$Foo</foo> <foo-directive>a (b, ' -directive foo dir1.f90
expect_line "directives : -directive, continuation and -canonic" '!$FOO A (B,C)' -canonic -directive foo dir1.f90
printf '      subroutine s\n!$foo a (b,\n!$foo& c)\n      end\n' > dir2.f
expect_xml "directives : -directive in fixed form" '<foo>!$foo</foo><cnt>&amp;</cnt> c)</foo-directive>' -directive foo dir2.f
printf 'subroutine s\n!$foo a (b, &\n!$acc & c)\nend subroutine\n' > dir3.f90
expect_error "directives : another sentinel in the continuation" "dir3.f90:2:7: Malformed foo directive" -directive foo dir3.f90
printf 'subroutine s\n!$ x = 1 + &\n!$ & 2\nend subroutine\n' > dir4.f90
expect_line "directives : continuation of !$ and -canonic" '!$ X=1+2' -openmp -canonic dir4.f90
printf 'subroutine s\n!$omp target map (to: a) &\n!$omp & private (b)\nend subroutine\n' > dir5.f90
expect_line "directives : continuation of OpenMP Target and -canonic" '!$OMP TARGET MAP (TO:A) PRIVATE (B)' -openmp-target -canonic dir5.f90
printf 'subroutine s\n!$acc parallel wait async (1)\nend subroutine\n' > dir6.f90
expect_xml "directives : clause without arguments before another one" \
  '<clause><N>wait</N></clause> <clause><N>async</N> (' -openacc dir6.f90
printf '      subroutine s\n!$ompx a\n      end\n' > dir7.f
expect_xml "directives : no blank after a sentinel in fixed form" '<C>!$ompx a</C>' -openmp-target dir7.f
printf 'subroutine s\n!$omp target if (a, b : c)\nend subroutine\n' > dir8.f90
expect_error "directives : two modifiers for IF" "Malformed OpenMP Target clause" -openmp-target dir8.f90
printf 'subroutine s\n!$omp parallel private (a+b)\nend subroutine\n' > dir9.f90
expect_error "directives : expression instead of a name" "Malformed OpenMP clause" -openmp dir9.f90

# Missing bounds

for l in 'do i = 1,' 'do i = , 2' 'do i = 1, , 2' 'do i = 1, 2,' 'do concurrent (i = 1:)' 'forall (i = :2) x (i) = 1' \
  'print *, (a (i), i = 1,)' 'print *, (a (i), i = 1, , 2)' 'x = [(i, i = , 2)]'
do
  printf '%s\nenddo\nend\n' "$l" > bound.f90
  expect_error "missing bound : $l" "bound.f90:1:" bound.f90
  grep -q -e 'Expected an expression' -e 'Expected a list element' out.log; report $? "missing bound : message"
done

# Missing expressions

while IFS= read -r l
do
  printf 'subroutine s\n%s\nend\n' "$l" > missing.f90
  for opt in -flat-op-expr -flat-expr ''
  do
    expect_error "missing expression : $l $opt" "missing.f90:2:" $opt missing.f90
    grep -q -e 'Expected an expression' -e 'Expected an operand' -e 'Expected a list element' out.log
    report $? "missing expression : message, $l $opt"
  done
done << 'EOF'
x =
x = ()
x = a +
x = a * (b +)
x = f (a,,b)
x = a (,1)
x = a (:,)
x = [1,,2]
x = [1,2,]
p =>
call f (a,,b)
call f (,a)
call f (k=)
if () x = 1
where () x = 1
print *,
print *, a,,b
write (*,*) a,
write (unit=) a
allocate (a (1), stat=)
integer :: i =
integer :: a (,2)
parameter (n=)
data x / 1,,2 /
character (len=) :: c
EOF

for l in 'case (:)' 'case (1,,2)' 'case ()'
do
  printf 'select case (i)\n%s\nend select\nend\n' "$l" > missing.f90
  expect_error "missing expression : $l" "missing.f90:2:" missing.f90
done

# Expressions which may be omitted

cat > optional.f90 << 'EOF'
subroutine s
integer :: a (2:,:)
character (len=:), allocatable :: c
call f ()
x = f () + a (:,2:) + b (::2)
x = [integer ::]
print *
write (*,*)
select case (i)
case (10:)
case (:5, 7)
end select
end subroutine
EOF
"$fxtran" -o t.xml optional.f90; report $? "optional expressions"

printf 'interface\nsubroutine s\nimport, only : a, b\nend\nsubroutine s1\nimport, none\nend\nsubroutine s2\nimport, all\nend\nend interface\nend\n' > import.f90
expect_xml "IMPORT, ONLY" 'import, only : <import-N-LT><N><n>a</n></N>, <N>' import.f90
expect_xml "IMPORT, NONE" '<import-stmt>import, none</import-stmt>' import.f90
expect_xml "IMPORT, ALL" '<import-stmt>import, all</import-stmt>' import.f90

# Extension of compilers : comma before the list of items

printf 'write (*,*), a\nread (*,*), b\nend\n' > comma.f90
expect_xml "WRITE (*,*), A" '), <output-item-LT><output-item><named-E>' comma.f90
expect_xml "READ (*,*), A" '), <input-item-LT><input-item><named-E>' comma.f90

# -canonic : each statement is alone on its line, without a blank before it

printf 'x = 1; y = 2 ; z = a (1);end = 3;; if (x) y = 1\n;  call s;\nend\n' > can1.f90
printf '      x = 1.d0; ! Comment\n\t\n      y = 2\n      end\n'              > can2.f
for f in can1.f90 can2.f
do
  "$fxtran" -canonic -o t.xml $f && ! sed -e 's/<[^>]*>//g' t.xml | grep -q '^ '
  report $? "-canonic : no blank after a semicolon, $f"
done
expect_line "-canonic : statements separated by a semicolon" 'CALL S' -canonic can1.f90

exit $failed
