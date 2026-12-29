# tswb

TSWB v2 container codec in C++20. This is the first piece of the hybrid Wasm and server design.

Prototype only, not independently audited. Artifacts carry detached ML-DSA-87 signatures
(`tswb/mldsa.hpp`).

Needs CMake, a C++20 compiler, OpenSSL 3.5 or later and zstd.
With an older OpenSSL, `test.sh` uses Docker.

    bash test.sh

See [docs/decisions.md](docs/decisions.md). License: Apache 2.0.
