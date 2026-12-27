#!/bin/bash
#
# Test the installed packages; run in the install container, after debian-install.sh

set -e

cd $(mktemp -d)

printf 'PROGRAM P\n  X = 1\nEND PROGRAM\n' > p.F90

check ()
{
  if grep -q '<program-stmt>' $2
  then
    echo "ok     : $1"
  else
    echo "FAILED : $1"
    exit 1
  fi
}

fxtran -o p.xml p.F90
check "fxtran" p.xml

perl -Mfxtran -e 'print &fxtran::run ("PROGRAM P\nEND PROGRAM\n")' > perl.xml
check "libfxtran-perl" perl.xml

python3 -c 'import fxtran; print (fxtran.run ("PROGRAM P\nEND PROGRAM\n"))' > python.xml
check "python3-fxtran" python.xml

cat > c.c << 'EOF'
#include <stdio.h>
#include <FXTRAN/RUN.h>

int main ()
{
  char * argv[] = {"fxtran", "_.F90"}, * xml = NULL, * err = NULL;
  int rc = FXTRAN_RUN (2, argv, "PROGRAM P\nEND PROGRAM\n", &xml, &err);
  printf ("%s", xml ? xml : err);
  return rc;
}
EOF

if which gcc > /dev/null
then
  gcc -Wall -Werror -o c.x c.c -lfxtran
  ./c.x > c.xml
  check "libfxtran-dev" c.xml
fi

for f in $(dpkg -L fxtran libfxtran-perl | grep '/man/man.*/.*gz$')
do
  [ -s $f ]
  echo "ok     : $f"
done
