#!/bin/bash
#
# Build the Debian packages in ../fxtran-packages ; run from the top of the source tree, in the build container
#
# The source package is made of the files tracked by git (with the contents of the working tree) without packaging/,
# so that build products and local files are ignored.

set -e

top=$PWD
version=$(sed -n '1s/^fxtran (\(.*\)-.*).*/\1/p' packaging/debian/changelog)
upstream=$(sed -n 's/^#define FXTRAN_VERSION "\(.*\)".*/\1/p' include/FXTRAN/VERSION.h)

if [ "$version" != "$upstream" ]
then
  echo "Version $version in packaging/debian/changelog, but $upstream in include/FXTRAN/VERSION.h" 1>&2
  exit 1
fi

work=$(mktemp -d)
trap "rm -rf $work" EXIT

git ls-files -z -- ':!packaging' |
  while read -r -d '' f; do [ -e "$f" ] && printf '%s\0' "$f"; done |
  tar -czf $work/fxtran_$version.orig.tar.gz --null --files-from=- --transform "s,^,fxtran-$version/,S"

cd $work
tar xf fxtran_$version.orig.tar.gz
cp -r $top/packaging/debian fxtran-$version/debian
cd fxtran-$version

dpkg-buildpackage -us -uc
cd ..
lintian *.changes || true

packages=$top/../fxtran-packages
rm -rf $packages
mkdir $packages
find . -maxdepth 1 -type f -exec mv {} $packages \;
ls -l $packages
