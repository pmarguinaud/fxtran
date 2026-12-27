#!/bin/bash
#
# Check that each type of statement (table FXTRAN_statement_list) is in the references of the tests. The table
# and the recognition of statements are written separately: a type which is never recognised gives a broken-stmt.
#
# Usage: FXTRAN=path/to/fxtran ./types.sh tag ... ; tag = types which are never recognised

fxtran=${FXTRAN:-../../bin/fxtran}

types=$("$fxtran" -dump-stmt-list | sed -n 's/^"\([^"]*\)".*/\1/p' | sort -u)
[ -n "$types" ] || { echo "FAILED : cannot get the list of statements"; exit 1; }

except=$(printf '%s\n' "$@" | sort -u)
seen=$(grep -rhoE --include='*.xml' '<[A-Za-z-]+-stmt[ >]' ../*/xml | tr -d '<> ' | sort -u)

failed=0

for type in $(comm -23 <(echo "$types") <(sort -u <(echo "$seen") <(echo "$except")))
do
  echo "FAILED : $type is not in the references: add a test, or check that this statement is recognised"
  failed=1
done

for type in $(comm -12 <(echo "$seen") <(echo "$except"))
do
  echo "FAILED : $type is recognised: remove it from the exceptions"
  failed=1
done

for type in $(comm -13 <(echo "$types") <(echo "$except"))
do
  echo "FAILED : $type is not a type of statement: remove it from the exceptions"
  failed=1
done

[ $failed = 0 ] && echo "ok     : $(echo "$types" | wc -l) types of statements, $# never recognised as expected"

exit $failed
