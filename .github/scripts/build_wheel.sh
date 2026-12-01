#!/usr/bin/env bash
#
# Build the fxtran wheel INSIDE a manylinux container (see the release
# workflow), with the repository bind-mounted at /src. The wheel is written in
# /src/wheelhouse, repaired by auditwheel (manylinux tag).
#
# Usage: build_wheel.sh HOST_UID HOST_GID
#   HOST_UID, HOST_GID: user and group of the runner (the container runs as
#   root: the outputs are given back to the runner user)

set -e

HOST_UID="$1"
HOST_GID="$2"
WHEELHOUSE=/src/wheelhouse

cd /src
trap 'chown -R "${HOST_UID}:${HOST_GID}" "${WHEELHOUSE}" 2>/dev/null || true' EXIT

# A CPython of the image: the wheel uses the stable ABI (cp36-abi3), any
# version builds it
PYEXE=""
for py in /opt/python/cp312-cp312/bin/python /opt/python/cp311-cp311/bin/python \
          /opt/python/cp310-cp310/bin/python; do
    if [ -x "${py}" ]; then
        PYEXE="${py}"
        break
    fi
done
if [ -z "${PYEXE}" ]; then
    echo "No python found in /opt/python"
    exit 1
fi
"${PYEXE}" --version
gcc --version | head -1

# auditwheel is in the manylinux images
command -v auditwheel > /dev/null || {
    "${PYEXE}" -m venv /tmp/buildtools
    /tmp/buildtools/bin/pip install auditwheel
    export PATH="/tmp/buildtools/bin:${PATH}"
}

# Wheel (the fxtran sources are compiled into the extension), then manylinux
# tag by auditwheel
rm -rf /tmp/rawwheel "${WHEELHOUSE}"
"${PYEXE}" -m pip wheel --no-deps -v -w /tmp/rawwheel ./python3
auditwheel show /tmp/rawwheel/*.whl
auditwheel repair -w "${WHEELHOUSE}" /tmp/rawwheel/*.whl
ls -l "${WHEELHOUSE}"
