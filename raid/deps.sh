#!/usr/bin/env bash
# Usage: bash raid/deps.sh linux|android|windows
set -euo pipefail
cd "$(dirname "$0")/.."
target=${1:-linux}
case "$target" in linux|android|windows);; *) exit 2;; esac
root="$PWD/.build/net/$target"
if test -f "$root/ok";then exit 0;fi
mkdir -p "$root"
cd "$root"
fetch(){
    if ! test -f "$1";then curl -fLsS --retry 2 "$2" -o "$1.part"; mv "$1.part" "$1"; fi
    echo "$3  $1" | sha256sum -c -
    tar xzf "$1"
}
fetch juice.tar.gz https://codeload.github.com/paullouisageneau/libjuice/tar.gz/refs/tags/v1.7.6 eeff67ebd5c163e219d93dc1957ec0c60bf9d9e3df5fcf4e7560fdd71d4db062
fetch sodium.tar.gz https://download.libsodium.org/libsodium/releases/libsodium-1.0.22.tar.gz adbdd8f16149e81ac6078a03aca6fc03b592b89ef7b5ed83841c086191be3349
flags=()
opts=()
if [ "$target" = android ];then
    ndk=${ANDROID_NDK_HOME:-${BUILD_DIR:?}/android-ndk-r27c}
    export PATH="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin:$PATH"
    export CC=aarch64-linux-android26-clang AR=llvm-ar RANLIB=llvm-ranlib STRIP=llvm-strip
    flags+=(-DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26)
    opts+=(--host=aarch64-linux-android)
elif [ "$target" = windows ];then
    export CC=${MINGW_CC:-x86_64-w64-mingw32-gcc}
    flags+=(-DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER="$CC" -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres)
    opts+=(--host=x86_64-w64-mingw32)
fi
cmake -S libjuice-1.7.6 -B ice -DBUILD_SHARED_LIBS=OFF -DNO_TESTS=ON -DNO_SERVER=ON -DCMAKE_BUILD_TYPE=Release "${flags[@]}"
cmake --build ice -j3
mkdir -p lib include
cp ice/libjuice.a lib/
cp -R libjuice-1.7.6/include/juice include/
cd libsodium-1.0.22
./configure --prefix="$root" --disable-shared --enable-static --with-pic --disable-dependency-tracking "${opts[@]}"
make -s -j3
make -s install
test -s "$root/lib/libsodium.a"
touch "$root/ok"
