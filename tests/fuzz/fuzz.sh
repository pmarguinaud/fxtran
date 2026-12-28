#!/bin/bash
#
# Look for inputs which crash fxtran, or give a wrong result (see fuzz.c). libFuzzer changes the files of tests/, and
# keeps the changes which reach new parts of the code.
#
#   cmake -S . -B build-fuzz -DFXTRAN_FUZZ=ON -DCMAKE_C_COMPILER=clang
#   cmake --build build-fuzz -j --target fuzz
#   tests/fuzz/fuzz.sh build-fuzz [SECONDS [MODE ...]]
#   RUNS=10000 tests/fuzz/fuzz.sh build-fuzz
#
# Each mode (a set of options of fxtran) runs for 60 seconds by default, as many modes at the same time as there are
# processors, or JOBS=n. In build-fuzz/fuzz/MODE:
#   seeds     files of tests/
#   corpus    inputs found by libFuzzer; they are used again by the next run
#   problems  inputs which cause a problem
#   log       output of libFuzzer
#
# The inputs are random: they change from one run to another. With RUNS=n, each mode reads n inputs without a limit of
# time, always the same ones for a given version of fxtran: the seed is 1 (or SEED=n), and corpus is not used.
#
# Status: 0, or 1 if there is a problem.

usage="Usage: $0 BUILD_DIRECTORY [SECONDS [MODE ...]]"
[ $# -ge 1 ] || { echo "$usage"; exit 1; }

build=$(readlink -f "$1")
export seconds=${2:-60}
shift; shift
modes=${*:-free fixed tags openmp openmptarget cpp namelist}

export fuzz="$build/tests/fuzz" work="$build/fuzz"
[ -x "$fuzz" ] || { echo "Cannot find $fuzz"; echo "$usage"; exit 1; }

cd "$(dirname "$0")/.." || exit 1

# add_seeds mode find_arguments... : different directories have files with the same name
add_seeds ()
{
  local mode=$1 f n
  shift
  find "$@" -type f -o -type l | while read -r f
  do
    n=${f#./}
    cp -L "$f" "$work/$mode/seeds/${n//\//_}"
  done
}

for mode in $modes
do
  mkdir -p "$work/$mode/seeds" "$work/$mode/corpus" "$work/$mode/problems" || exit 1
  free="f95/*.f90 f03/*.f90 f23/*.f90 statements/*.F90 roundtrip/src/*90"
  case $mode in
    free|tags)    add_seeds $mode $free ;;
    fixed)        add_seeds $mode $(find . -iname '*.f') ;;
    openmp)       add_seeds $mode $(find OpenMP OpenACC -iname '*.f90') ;;
    openmptarget) add_seeds $mode $(find OpenMP OpenMPTarget -iname '*.f90') ;;
    cpp)          add_seeds $mode $free $(find OpenACC roundtrip -iname '*.f90') ;;
    namelist)     ;;
    *)            echo "Unknown mode $mode"; exit 1 ;;
  esac
  [ ! -d fuzz/inputs/$mode ] || add_seeds $mode fuzz/inputs/$mode
done

# Words that libFuzzer inserts: those of the tags of fxtran are mostly keywords of Fortran and of the directives
{
  sed -n 's/^#define FXTRAN_STRING_[A-Z0-9_]* *"\([a-z0-9]*\)"$/"\1"/p' ../src/FXTRAN_ALPHA.h
  printf '"%s"\n' '!$omp ' '!$acc ' '!$omp& ' '!$ ' 'end ' '&\x0a' '\x0a&' '\x0a      ' '\x0a     &' '::' '=>' '**' '//' \
    '(/' '/)' '.and.' '.true.' '1.e0_8' "''" '\"\"' '/*' '*/' '#define ' '#if ' '#else\x0a' '#endif\x0a' '##' '\\\x0a' '\x09' '\x0d\x0a'
} | sort -u > "$work/dictionary"

run ()
{
  local mode=$1 dir="$work/$1" corpus="$work/$1/corpus" options="" fixed="" status n file

  if [ -n "$RUNS" ]
  then
    corpus="$dir/corpus-runs"
    rm -rf "$corpus"
    options="-runs=$RUNS -seed=${SEED:-1}"
    # The addresses of the memory have an effect on the inputs, and depend on the size of the environment
    fixed="env -i PATH=$PATH FXTRAN_FUZZ_MODE=$mode"
    [ -z "$LD_LIBRARY_PATH" ] || fixed="$fixed LD_LIBRARY_PATH=$LD_LIBRARY_PATH"
    [ $mode != cpp ] || fixed="$fixed ASAN_OPTIONS=detect_leaks=0"
    setarch -R true 2> /dev/null && fixed="setarch -R $fixed"
  else
    options="-max_total_time=$seconds"
  fi

  mkdir -p "$corpus"

  # The preprocessor does not release its memory (there is only a limit for each allocation), and prints messages
  if [ $mode = cpp ]
  then
    export ASAN_OPTIONS=detect_leaks=0
    options="$options -detect_leaks=0 -close_fd_mask=2 -rss_limit_mb=0 -malloc_limit_mb=4096"
  fi

  FXTRAN_FUZZ_MODE=$mode $fixed "$fuzz" -timeout=10 -rss_limit_mb=4096 -max_len=8192 \
    -dict="$work/dictionary" -artifact_prefix="$dir/problems/" -print_final_stats=1 $options \
    "$corpus" "$dir/seeds" > "$dir/log" 2>&1
  status=$?

  n=$(sed -n 's/^stat::number_of_executed_units: *//p' "$dir/log")

  if [ $status = 0 ]
  then
    echo "ok     : fuzz, $mode, ${n:-0} inputs"
    return 0
  fi

  file=$(sed -n 's/.*Test unit written to //p' "$dir/log" | tail -n 1)
  echo "FAILED : fuzz, $mode, ${n:-0} inputs: ${file:-see $dir/log}"
  if [ -n "$file" ]
  then
    FXTRAN_FUZZ_MODE=$mode "$fuzz" -timeout=10 "$file" 2>&1 |
      grep -a -m 8 -E '^FAILED|^  (source|XML) |runtime error:|^SUMMARY|ERROR: AddressS|ERROR: LeakS|timeout|#[0-9]+ .*/src/' | sed 's/^/  /'
    echo "  Make it small : FXTRAN_FUZZ_MODE=$mode $fuzz -minimize_crash=1 -max_total_time=60 -exact_artifact_path=SMALL $file"
    echo "  Read it again : FXTRAN_FUZZ_MODE=$mode $fuzz SMALL"
    echo "  Once it is corrected, add the small file to tests/fuzz/inputs/$mode"
  fi
  return 1
}
export -f run

printf '%s\n' $modes | xargs -P "${JOBS:-$(nproc)}" -I{} bash -c 'run {}' || exit 1
