#!/bin/bash
#
# Enter the install container as root, or run a command in it; what is installed stays in the container. The packages
# are in /root/fxtran

if [ $# -eq 0 ]
then
  set -- bash
fi

exec singularity exec --cleanenv --no-home --fakeroot --writable --bind $(dirname $PWD)/fxtran-packages:/root/fxtran \
  --bind $PWD/scripts/singularity:/mnt --pwd /root/fxtran ../singularity.fxtran-install "$@"
