#!/bin/sh
# SPDX-License-Identifier: MIT
# Exercise installed headers and libraries without writing to system paths.
set -eu
cd "$(dirname "$0")/.."
stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT
make install PREFIX="$stage"
export PKG_CONFIG_PATH="$stage/lib/pkgconfig"
export LD_LIBRARY_PATH="$stage/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export XCMPLIB_LIBRARY="$stage/lib/libxcmplib.so"
(cd bindings/go && CGO_CFLAGS="-I$stage/include" go test -count=1 ./...)
(cd bindings/node && make -B && node test.js)
dotnet run --project bindings/dotnet/Tests -p:NuGetAudit=false
python3 bindings/python/test_codec.py
