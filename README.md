# tswb

TSWB v2 container codec in C++20. This is the first piece of the hybrid Wasm and server design.

Prototype only, not independently audited. No signature scheme is included yet:
`decode` refuses everything unless you supply a verifier.

Needs CMake, a C++20 compiler, OpenSSL and zstd.

    bash test.sh

See [docs/decisions.md](docs/decisions.md). License: Apache 2.0.
