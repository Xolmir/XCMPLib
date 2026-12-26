#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
cd "$(dirname "$0")/.."
make libxcmplib.so
export LD_LIBRARY_PATH="$PWD${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
RUSTFLAGS="-L native=$PWD" cargo test --manifest-path bindings/rust/Cargo.toml --offline
zig test bindings/zig/xcmp.zig -Iinclude -L. -lxcmplib -lc
jdk=${JAVA_HOME:-$(dirname "$(dirname "$(readlink -f "$(command -v javac)")")")}
mkdir -p build/java
javac -h build/java -d build/java bindings/java/*.java
c++ -std=c++17 -I"$jdk/include" -I"$jdk/include/linux" -Iinclude -Ibuild/java -shared -fPIC \
    bindings/java/codec.cpp -L. -lxcmplib -o build/java/libxcmpjni.so
java -Xcheck:jni -ea -Djava.library.path=build/java -cp build/java Test
