# Decisions and open items

## Choices made where the design was open or changed
- Signatures are ML-DSA-87 (FIPS 204) with an empty context string; the domain tag is in the signed region.
- Signature is detached. The `trailing_sig` flag is rejected as unknown.
- Signed region is `"tswb-v2-artifact\0" || header[0:28] || sha256` (adds a domain tag).
- The signature is verified before decompression (design 2.4 had it after).
- `payload_len` must equal the bytes that follow the header.
- Delta frames are rejected until a patch format and `base_sha256` placement are defined.
  `base_sha256` should also be covered by the signature.

## Still open
- Key IDs, key rotation and where the signing seed is stored.
- Independent test vectors. Current tests only check that this code agrees with itself.
- `kind` values (design 6.2). Callers must reject kinds they do not know.
- Real size limits. The defaults in `Limits` are placeholders.
- Whether `pq-id` (Go, gRPC) stays as the identity service beside the C++ API.

## Next
1. Emscripten build of the decoder. OpenSSL and zstd need Wasm builds.
2. HTTP API (design 3): idempotency, ledger and outbox, artifact authorization.
3. Release pipeline and gates (design 5).
