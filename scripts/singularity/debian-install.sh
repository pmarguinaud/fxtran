#!/bin/bash
#
# Install the packages of ../fxtran-packages ; run in the install container
#
# The files are given to apt, so they are installed even if Debian has a package with a higher version

set -e

export DEBIAN_FRONTEND=noninteractive

apt-get update
apt-get install -y --allow-downgrades --reinstall $(ls /root/fxtran/*.deb | grep -v dbgsym)
