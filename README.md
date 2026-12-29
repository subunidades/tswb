# tswb

TSWB v2 codec, Wasm decoder and prototype API in C++20, following the hybrid Wasm and server design.

Prototype only, not independently audited. Artifacts carry detached ML-DSA-87 signatures
(`tswb/mldsa.hpp`).

Needs CMake, a C++20 compiler, OpenSSL 3.5 or later, zstd and SQLite.
`test.sh` uses Docker when OpenSSL is older or Emscripten is missing.

The Wasm build exports `decode(bytes, publicKey, signature)`. Pin the public key in the
application. `interop/main.go` regenerates the Go-signed vectors (needs Go 1.27 and `zstd`).

    bash test.sh

## Layout, in the order the pieces build on each other

1. `include/`, `src/`: container format and ML-DSA-87 signatures.
2. `wasm/`: browser decoder. CI saves it as `assets/<content hash>/` with a `manifest.json`.
3. `server/`: `POST /v1/jobs`, `GET /v1/jobs/{id}`, `GET /v1/artifacts/{sha256}`.

The server has no worker yet, so jobs stay queued until something calls `Store::complete`.
It speaks plain HTTP on 127.0.0.1 and needs a TLS proxy in front. See `server/main.cpp`
for its settings.

See [docs/decisions.md](docs/decisions.md). License: Apache 2.0.
