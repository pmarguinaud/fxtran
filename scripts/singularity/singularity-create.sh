#!/bin/bash
#
# Create an image (a directory) of Debian unstable, in ..
#
# Usage: singularity-create.sh NAME PACKAGE...

set -e

image=singularity.$1
shift

export SINGULARITY_TMPDIR=$HOME/tmp/singularity
export TMPDIR=$SINGULARITY_TMPDIR

mkdir -p $SINGULARITY_TMPDIR
chmod 700 $SINGULARITY_TMPDIR

def=$(mktemp --suffix=.def)
trap "rm -f $def" EXIT

cat > $def << EOF
Bootstrap: docker

From: debian:unstable

%files
$(for f in /usr/local/share/ca-certificates/*.crt; do [ -f $f ] && echo "  $f $f"; done)

%post
  export DEBIAN_FRONTEND=noninteractive
  set -e
  echo 'exit 101' > /usr/sbin/policy-rc.d
  chmod +x /usr/sbin/policy-rc.d
  dpkg-divert --local --rename --add /usr/bin/systemd-tmpfiles
  ln -sf /bin/true /usr/bin/systemd-tmpfiles
  echo 'APT::Sandbox::User "root";' > /etc/apt/apt.conf.d/99singularity
  apt-get update
  apt-get full-upgrade -y
  apt-get install -y ca-certificates locales $*
  update-ca-certificates
  mkdir -p /root/fxtran

%environment
  export LANG=C.UTF-8
  export LC_ALL=C.UTF-8
EOF

singularity build --fakeroot --sandbox ../$image $def
