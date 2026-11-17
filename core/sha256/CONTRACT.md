# CONTRACT: core/sha256/

## Job
SHA-256 of bytes (FIPS 180-4).

## Owns
- `core/sha256/`

## Publishes (`core/sha256/sha256.h`)
- `void sha256(const void *data, size_t len, uint8_t out[32])`: the
  digest of `len` bytes.
- `void sha256_hex(const void *data, size_t len, char out[65])`: the same,
  as 64 lower-case hex digits and a NUL.

## Uses
- `core/types.h`

## Behaviours (QA tests each one)
- **B1** The FIPS 180-4 / NIST test vectors give their digests: "" ,
  "abc", the 448-bit and 896-bit messages, and one million "a".
- **B2** Lengths 55, 56, 63, 64 and 65 bytes (the padding edges) match
  `sha256sum` of the same bytes.
- **B3** `sha256_hex` is the hex form of `sha256`, lower case.

## Rules here
- core: no I/O, no malloc, no globals. Written from the standard; no
  copied code.

## Done when
- `ctest --test-dir build -R '^core/sha256/'` passes; `make check` passes
- only core/sha256/ changes (in a swarm: the task's OWN line)
