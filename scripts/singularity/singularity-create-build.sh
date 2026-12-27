#!/bin/bash
#
# Create the image ../singularity.fxtran-build: Debian unstable with the tools and the build dependencies of the packages

$(dirname $0)/singularity-create.sh fxtran-build \
  build-essential debhelper devscripts lintian fakeroot git cmake \
  libperl-dev libxml-libxml-perl libxml-xpath-perl python3-dev
