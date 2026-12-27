#!/bin/bash
#
# Enter the build container, or run a command in it

if [ $# -eq 0 ]
then
  set -- bash
fi

exec singularity exec --cleanenv --bind $(dirname $PWD) --pwd $PWD ../singularity.fxtran-build "$@"
