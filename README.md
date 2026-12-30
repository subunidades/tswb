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

`tswb-worker` runs queued jobs. For now a job just returns its input as a signed artifact.
The server speaks plain HTTP on 127.0.0.1 and needs a TLS proxy in front.

## Test page

CI publishes `web/` to GitHub Pages. It records and trims a clip, approves it with a passkey
(not yet tried with a real one) and verifies signed TSWB files. It takes public keys from files
for testing; a real application must establish which keys it trusts.

## Platforms

CI builds and tests the native code on Linux, Windows and macOS. The Wasm build runs on Linux.
On Windows, restrict access to the seed file yourself.

## Try it (Linux, after `bash test.sh` on a system with OpenSSL 3.5)

    build/tswb-worker keygen seed.key public.bin     # throwaway test key
    export TSWB_DB=tswb.db TSWB_PUBLIC_KEY=public.bin
    export TOKEN="$(openssl rand -hex 32)"
    TSWB_TOKENS="$TOKEN:demo:me" build/tswb-server &
    TSWB_SEED=seed.key build/tswb-worker &
    curl -H "Authorization: Bearer $TOKEN" -H "Idempotency-Key: 1" -d hello localhost:8080/v1/jobs

See the [implementer's guide](docs/implementers.md) and [decisions](docs/decisions.md). License: Apache 2.0.
