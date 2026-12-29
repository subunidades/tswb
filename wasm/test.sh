#!/usr/bin/env bash
# Builds the decoder for WebAssembly and tests it in Node. Uses Docker if emcc is absent.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"

if ! command -v emcc >/dev/null; then
  exec docker run --rm -v "$root":/src:ro emscripten/emsdk:4.0.9 bash -ec \
    'cp -r /src /tmp/work && bash /tmp/work/wasm/test.sh'
fi

work="${TSWB_WASM_BUILD:-$root/build/wasm}"
mkdir -p "$work" && cd "$work"
jobs="$(nproc)"

# Dependencies are pinned by commit, so a moved tag cannot change the build.
fetch() { # directory url tag commit
  [ -d "$1" ] || git clone -q --depth 1 --branch "$3" "$2" "$1"
  [ "$(git -C "$1" rev-parse HEAD)" = "$4" ] || { echo "$1: unexpected commit" >&2; exit 1; }
}
fetch openssl https://github.com/openssl/openssl.git openssl-3.5.4 c1eeb9406b6142148f267594197d853403d10208
fetch zstd https://github.com/facebook/zstd.git v1.5.7 f8745da6ff1ad1e7bab384bd1f9d742439278e99

if [ ! -f openssl/libcrypto.a ]; then
  (cd openssl
   emconfigure ./Configure linux-generic32 no-asm no-threads no-shared no-dso no-engine \
     no-module no-tests no-apps no-docs no-sock no-ui-console no-autoload-config \
     --cross-compile-prefix= >/dev/null
   emmake make -j"$jobs" build_generated libcrypto.a >../openssl.log 2>&1) ||
    { tail -30 openssl.log; exit 1; }
fi

mkdir -p zobj
for f in zstd/lib/{common,compress,decompress}/*.c; do
  emcc -O2 -DZSTD_DISABLE_ASM -Izstd/lib -Izstd/lib/common -c "$f" -o "zobj/$(basename "${f%.c}").o"
done
emar rcs libzstd.a zobj/*.o

em++ -std=c++20 -O2 -Wall -Wextra -Werror \
  -I"$root/include" -isystem openssl/include -isystem zstd/lib \
  "$root/src/tswb.cpp" "$root/src/mldsa.cpp" "$root/wasm/bindings.cpp" \
  openssl/libcrypto.a libzstd.a -lembind \
  -sMODULARIZE=1 -sEXPORT_NAME=createTswb -sENVIRONMENT=web,worker,node \
  -sFILESYSTEM=0 -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=256MB -o tswb.js

node "$root/wasm/test.cjs" "$work/tswb.js" "$root/tests/vectors"
ls -l tswb.js tswb.wasm
