#!/usr/bin/env bash
#
# Check that the release tag is the version of python3/setup.py
#
# Usage: check_version.sh TAG

set -e

TAG="$1"
VERSION=$(sed -n 's/^ *version *= *"\([^"]*\)".*/\1/p' "$(dirname "$0")/../../python3/setup.py")

if [ -z "${VERSION}" ]; then
    echo "::error::No version found in python3/setup.py"
    exit 1
fi
if [ "${TAG}" != "${VERSION}" ]; then
    echo "::error::The tag (${TAG}) differs from the version of python3/setup.py (${VERSION})"
    exit 1
fi
echo "Version ${VERSION}"
