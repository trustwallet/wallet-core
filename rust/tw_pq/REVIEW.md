# Security review and benchmarks

By Paul O'Neil, founder of Quantova.

This records the review the crate went through before it was offered to wallet-core, so a maintainer can reproduce every claim rather than take it on trust.

## How it was reviewed

The crate was put through repeated adversarial rounds. Each round tried to forge a signature, open a backup it should not open, strip the post quantum half, drive the generator into a bad state, and feed malformed bytes into every parser. Every finding was reproduced, fixed in code, and pinned with a regression test that fails before the fix and passes after it. Nothing was marked closed on reasoning alone.

## What the rounds found and how each was closed

- Short caller entropy narrowed the post quantum keygen. Closed by conditioning all caller entropy through HKDF to a full length seed and rejecting anything under the minimum.
- Zero or degenerate entropy could stall a derivation. Closed by a bounded retry over a separate labelled path, so a derivation always terminates with a valid key.
- A Q2 blob with a spliced public and secret pair was accepted. Closed by a sign then verify self test on import, so a mismatched pair is rejected before use.
- The key encapsulation combiner was a plain derivation over the two secrets. Closed by binding the ML-KEM ciphertext, the ephemeral key and the recipient static keys into the transcript, the X-Wing shape, so the shared secret is non malleable.
- Long lived secret seeds stayed in memory after use. Closed by zeroizing them on every derivation path.
- An oversized context past the FIPS limit was untested. Closed by a test that proves both signers return a clean error and never panic.

No critical, high or medium finding remains open. The one accepted risk is RUSTSEC-2026-0387, a timing advisory in the shared k256 line that the whole wallet-core workspace carries, recorded openly in deny.toml rather than forked for this crate alone.

## Conformance

Key generation, signing and key encapsulation are byte exact against the NIST ACVP known answers, vectors pinned to a fixed upstream commit. ML-DSA-65 keyGen and sigGen under FIPS 204 reproduce the exact keys and the exact deterministic signatures from NIST inputs, and verification accepts the NIST signature and rejects a flipped byte. ML-KEM-768 keyGen and encapDecap under FIPS 203 reproduce the exact keys, ciphertext and shared secret. SLH-DSA-SHA2-128s keyGen under FIPS 205 reproduces the exact keys from the NIST seeds.

## Tests

Forty seven tests pass, covering the known answers, the signing and encapsulation round trips, deterministic recovery from the seed, the recoverable opt in over an existing key, the Q1 and Q2 formats, the sealing and recovery of backup material, and the full set of tamper, wrong recipient, short entropy, short master seed, oversized context and malformed input rejections. Frozen output tests pin the exact bytes a wallet signs and seals, so any drift that would move what a wallet already produced breaks the build.

## Branch audit

An independent branch audit ran three adversarial passes over this revision and found no critical, no high in the cryptography, no forgery path and no memory safety or parser fault. It raised one high severity recoverability gap and a set of hardening items, all now closed.

- The opt in constructor minted the post quantum key from the caller generator, so an account enabled over an existing key was not recoverable from the mnemonic. Closed by deriving that key deterministically from the same secret, so restoring the classical key reproduces the identical post quantum key and Q1 address. A fresh random account is documented as the one case whose Q2 blob must be kept.
- The master seed had no length floor. Closed by rejecting a seed under sixteen bytes on every derivation path.
- The deterministic signer is the fallback for a host with no generator. The generator based sign path is the hedged mode and is the recommended default where randomness is available.
- Transient copies of the exported secret are now held in a zeroizing wrapper and wiped before the export returns. The returned blob carries the secret in the clear, so wiping it after use stays the caller's duty.
- Hash based conformance is now a real NIST ACVP known answer test for SLH-DSA-SHA2-128s keyGen, not a determinism pin.
- The classical half signing the message rather than a context bound digest, the non unique signature envelope, and the Q2 self test not cross binding the classical key are all recorded as safe under the both must pass rule and left unchanged by design, since binding the context into the classical half would break the byte identical classical path that lets a classical only verifier still validate.

```
cargo test
cargo deny check
cargo build --target wasm32-unknown-unknown
```

## Benchmarks

Release build, single core, Apple arm64, deterministic generator. Regenerate with `cargo run --release --example bench`.

| operation | ms per op |
|---|---|
| sign keygen | 0.159 |
| derive from seed | 0.132 |
| sign | 0.275 |
| verify | 0.104 |
| kem keygen | 0.024 |
| kem encapsulate | 0.094 |
| kem decapsulate | 0.056 |
| seal 128 bytes | 0.099 |
| open 128 bytes | 0.059 |
| slh keygen | 68.565 |
| slh sign | 897.051 |
| slh verify | 1.119 |

The lattice signer, the key encapsulation and the seal are all sub millisecond. The hash based SLH-DSA signer is heavier and is offered as an opt in choice rather than the default.

## Supply chain

`cargo deny` reports advisories ok, bans ok, licenses ok, sources ok. The crate is Apache-2.0, the same license wallet-core carries, and adds no dependency to any existing crate until that crate opts in.
