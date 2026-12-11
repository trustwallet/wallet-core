# Quantova QCore for Trust Wallet Core

By Paul O'Neil, founder of Quantova.

The post quantum treatment for Trust Wallet, delivered as opt in hybrid capabilities that change no existing flow. It covers the three quantum exposed surfaces of a wallet, carries Quantova key formats, builds for every target the wallet ships to, and has its key generation checked byte for byte against the NIST known answers.

It is a Rust crate `tw_pq` that drops into the wallet-core rust workspace beside `tw_keypair`.

## The three surfaces it covers

A wallet is quantum exposed in three places. QCore closes all three, each opt in and hybrid, so a classical break and a quantum break would both be needed to defeat it.

- **Authenticate.** A hybrid secp256k1 and ML-DSA-65 signer under FIPS 204. A signature carries both parts and a verifier accepts only when both pass.
- **Recover.** The post quantum key derives deterministically from the existing wallet seed through hardened QCore paths, so turning quantum security on needs nothing new to back up. The same mnemonic always recovers the same keys. Turning quantum security on over an existing secp256k1 key derives the post quantum key from that same secret, so it recovers the same way. A freshly generated random account, by contrast, derives from no seed and its Q2 blob has to be kept.
- **Encrypt.** A hybrid secp256k1 ECDH and ML-KEM-768 key encapsulation under FIPS 203, combined through a SHA3 key derivation, with authenticated AES-256-GCM-SIV sealing of encrypted backups and recovery material.
- **Hash based signer.** A second signer, hybrid secp256k1 and SLH-DSA-SHA2-128s under FIPS 205, for assets and users that prefer a hash based foundation beside the lattice one. If the lattice assumption ever falls the hash based signer still stands.
- **Account.** One seed derived QCore account binds the signer and the encapsulation key, gives a Q1 address, and seals any asset's key material under its own encapsulation key for whole wallet quantum secure storage.

## Quantova key formats

- **Q1** is the public address, a Bech32m string over the SHA3-256 commitment of the public key, for example `q11gruzztnat...`.
- **Q2** is the private key blob, a versioned self describing export of the secret material.

## Conformance

Key generation, signing and key encapsulation are all byte exact against the NIST ACVP known answers, vectors pinned to `usnistgov/ACVP-Server` commit `c719d09ba78c58c8a2083f0967c23fafb2e088bc`.

- ML-DSA-65 keyGen under FIPS 204 reproduces the exact public and secret key from the NIST seed.
- ML-DSA-65 sigGen under FIPS 204 reproduces the exact deterministic signature from the NIST secret key, and verification accepts the NIST signature and rejects a flipped byte under the same context.
- ML-KEM-768 keyGen under FIPS 203 reproduces the exact encapsulation and decapsulation key from the NIST seed.
- ML-KEM-768 encapDecap under FIPS 203 reproduces the exact ciphertext and shared secret from the NIST message, and decapsulation recovers the exact NIST shared secret.
- SLH-DSA-SHA2-128s keyGen under FIPS 205 reproduces the exact public and secret key from the NIST seeds.

Forty seven tests in all, covering the known answers, the hybrid signing round trip, opt in over an existing secp256k1 key with a recoverable post quantum key, deterministic seed recovery, the Q1 and Q2 formats, the key encapsulation round trip and recovery, the sealing of backup material and its recovery from the same seed, and rejection of a changed message, a tampered classical part, a tampered post quantum part, a tampered ciphertext, a foreign account, a tampered sealed ciphertext, a tampered encapsulation, a wrong recipient, short entropy, a short master seed, an oversized context past the FIPS limit and an unknown seal version.

```
cargo test
```

## Builds

Native host and `wasm32-unknown-unknown` both build green. Entropy comes from the caller, so the crate carries no `getrandom` of its own. The browser wasm target uses the js backend for secp256k1's transitive dependency, matching how wallet-core builds for WASM.

```
cargo build --target wasm32-unknown-unknown
```

## Benchmark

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

The lattice signer, the key encapsulation and the seal are all sub millisecond, negligible against network and user confirmation time. The hash based SLH-DSA signer is heavier, its key generation near a tenth of a second and a signature near a second, which suits it as an opt in choice rather than the default.

## Sizes in bytes

| item | public | signature or ciphertext |
|---|---|---|
| hybrid signer | 1992 | 3380 |
| hybrid key encapsulation | 1217 | 1124 |

## Reuse and dependencies

The classical side reuses `k256`, already in the workspace. The new dependencies are `fips204`, `fips203` and `fips205` for the three NIST schemes, `hkdf` and `sha3` for QCore derivation, `aes-gcm-siv` for the seal, and `bech32` for the Q1 address. The three FIPS crates are the pure Rust implementations that carry the ACVP vectors upstream, which is why the key generation, the signatures and the encapsulation reproduce the NIST known answers here byte for byte. The crate is library only and changes no proven transaction flow.

## Next moves to carry it to users

Route the classical side through `tw_keypair`, expose the capabilities across the `TW*` C ABI, and generate the Swift, Kotlin and TypeScript bindings. Each is a focused follow up to do with the maintainers, and none touch the cryptography above.

## Author

Authored and maintained by Paul O'Neil, founder of Quantova, at github.com/paul-o-neil. The post quantum core is pluggable and in production binds to Quantova QCore.

## License and copyright

Copyright 2026 Paul O'Neil, Quantova Inc. Licensed under the Apache License, Version 2.0, the same license wallet-core carries, so Trust Wallet and anyone else may use, modify and redistribute the work. The license is a grant, not a transfer, so the copyright stays with the author and the copyright, author and NOTICE lines must be kept in any redistribution.
