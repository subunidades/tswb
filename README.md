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

CI publishes `web/` with the Wasm decoder to GitHub Pages. It verifies a signed file in the browser.
The page takes the public key from a file for testing. A real application must pin it.
It also records a clip and approves it with a passkey (not a TSWB signature). The page uses only
web standards. CI builds and tests the native code on Linux, Windows and macOS. On Windows, restrict access to
the seed file yourself: the worker cannot set owner-only permissions there.

## Try it (Linux, after `bash test.sh` on a system with OpenSSL 3.5)

    build/tswb-worker keygen seed.key public.bin     # throwaway test key
    export TSWB_DB=tswb.db TSWB_PUBLIC_KEY=public.bin
    export TOKEN="$(openssl rand -hex 32)"
    TSWB_TOKENS="$TOKEN:demo:me" build/tswb-server &
    TSWB_SEED=seed.key build/tswb-worker &
    curl -H "Authorization: Bearer $TOKEN" -H "Idempotency-Key: 1" -d hello localhost:8080/v1/jobs

See [docs/decisions.md](docs/decisions.md). License: Apache 2.0.
