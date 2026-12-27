#!/bin/bash
#
# Create the image ../singularity.fxtran-install: Debian unstable without development tools, to install and test the
# packages; the packages of .. are seen in /root/fxtran

$(dirname $0)/singularity-create.sh fxtran-install dpkg-dev
