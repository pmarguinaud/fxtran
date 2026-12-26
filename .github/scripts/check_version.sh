#!/usr/bin/env bash
#
# Check that the release tag is the version of include/FXTRAN/VERSION.h (used by the
# C library, the command and the Python package), and of the Perl module
#
# Usage: check_version.sh TAG

set -e

TAG="$1"
TOP="$(dirname "$0")/../.."
VERSION=$(sed -n 's/^#define FXTRAN_VERSION "\([^"]*\)".*/\1/p' "${TOP}/include/FXTRAN/VERSION.h")
PERL=$(sed -n "s/^our \$VERSION = '\([^']*\)'.*/\1/p" "${TOP}/perl5/lib/fxtran.pm")

if [ -z "${VERSION}" ]; then
    echo "::error::No version found in include/FXTRAN/VERSION.h"
    exit 1
fi
if [ "${PERL}" != "${VERSION}" ]; then
    echo "::error::The version of perl5/lib/fxtran.pm (${PERL}) differs from include/FXTRAN/VERSION.h (${VERSION})"
    exit 1
fi
if [ "${TAG}" != "${VERSION}" ]; then
    echo "::error::The tag (${TAG}) differs from the version of include/FXTRAN/VERSION.h (${VERSION})"
    exit 1
fi
echo "Version ${VERSION}"
