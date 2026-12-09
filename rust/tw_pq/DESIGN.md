# Post quantum upgrade path for wallet-core

## What this proposes

A complete and opt in path to make every wallet-core account resistant to a quantum adversary, with no change to any proven transaction flow and no chain wide migration. The cryptography is already built and open for review in #4975. This document sets out exactly how the switchover works surface by surface, how it fits the existing architecture, and the order in which it reaches the phone.

## Why this matters now

A quantum adversary does not need to exist today to threaten a wallet today. Signatures and public keys are already on chain in the open, and encrypted backups already sit in storage. An adversary can harvest that material now and break it later once a cryptographically relevant quantum computer arrives, so the exposure is present tense for anything already published or stored. Three surfaces carry that exposure.

- **Authentication.** A secp256k1 signature reveals the public key, and the public key is all a quantum adversary needs to recover the private key.
- **Recovery.** The seed behind an account protects every key derived from it, so the recovery story has to extend to the post quantum key without a second thing to back up.
- **Confidentiality.** An encrypted backup or a transport channel protected by an elliptic curve exchange can be recorded now and opened later.

## Design principles

- **Hybrid, never a swap.** Each surface keeps its classical primitive and adds a post quantum one beside it. A result holds unless the classical scheme and the post quantum scheme are both broken, so the change never lowers the floor it starts from.
- **Opt in per account.** Quantum security is a switch on an account, not a migration of the chain or the app. An account that does not turn it on behaves exactly as it does today.
- **Byte identical classical path.** The classical signature over a transaction is unchanged to the byte, so every mainnet proven flow stays proven.
- **Library first.** Everything lands in the rust core as a library with no user interface assumptions, so the bindings and the apps adopt it on their own schedule.

## The three surfaces

### Authentication

An account keeps its secp256k1 key and gains an ML-DSA-65 key under FIPS 204. A signature is the classical signature and the post quantum signature over the same message, carried together in a versioned envelope. A verifier accepts only when both parts pass.

```
   message
      |
      +---> secp256k1 sign  ---> classical signature
      |
      +---> ML-DSA-65 sign  ---> post quantum signature

   envelope = version  algorithm  classical signature  post quantum signature

   verify accepts the message only when
      secp256k1 verify passes  AND  ML-DSA-65 verify passes
```

Because the classical half is produced exactly as today, a verifier that does not yet read the post quantum half still reads the classical signature unchanged, and a verifier that does read it gains the lattice guarantee on top. Neither break alone forges a signature.

### Recovery

The post quantum key is not a second secret to store. It derives from the account's existing seed through a hardened derivation that is domain separated from the classical key, an HKDF over SHA3 with a distinct label per key type. The classical key draws from one labelled path with a retry over the scalar order, and the post quantum key draws a fixed length seed from another labelled path that feeds the FIPS generator. The same mnemonic that recovers the classical key recovers the post quantum key, so the backup story does not change and nothing new leaves the device. Turning quantum security on over an existing secp256k1 key derives the post quantum key from that same secret through its own hardened path, so that case recovers the same way with nothing new to back up. A seed under sixteen bytes is rejected, and a freshly generated random account is the one case that carries no seed and whose Q2 blob must be kept.

The deterministic signer, driven from caller entropy, is the fallback for a host with no generator. Where a generator is available the signer is driven from it instead, which is the hedged mode and the recommended default.

### Confidentiality

For encrypted backups and transport the account offers a hybrid key encapsulation. A sender runs a secp256k1 ECDH against an ephemeral key and an ML-KEM-768 encapsulation under FIPS 203 against the recipient, and the two shared secrets are combined through a SHA3 derivation into one key.

```
   sender                                    recipient hybrid public key
      |                                          |
      +-- ephemeral ECDH against classical ------+---> classical shared secret
      +-- ML-KEM-768 encapsulate ----------------+---> post quantum shared secret

   key = SHA3 derive ( classical shared secret  post quantum shared secret )

   envelope = version  algorithm  ephemeral classical key  ML-KEM ciphertext
```

The channel holds unless both are broken at once. On top of that key agreement the seal provides authenticated sealing of the backup and recovery material that can leave the device. It derives an AES-256-GCM-SIV key and nonce from the combined secret through a SHA3 derivation, runs a fresh encapsulation for every seal, and binds the encapsulation into the authentication, so a tampered backup, a tampered encapsulation or a wrong recipient fails to open rather than returning data. The cipher is nonce misuse resistant, so if a host ever drives two seals from the same entropy the worst case is that equal backups look equal, never a key loss or a forgery. A backup harvested today stays closed unless a secp256k1 break and an ML-KEM-768 break both land.

## A second signature family

Beside the lattice signer the suite carries a hash based signer, secp256k1 with SLH-DSA-SHA2-128s under FIPS 205, on scheme id three. It shares the same classical identity and the same both must pass rule, and it rests on a different hard problem, so a wallet can sign and verify for any quantum secure asset whichever family it trusts, and if the lattice assumption ever falls the hash based signer still stands. The signature is larger and signing is slower, which suits an opt in choice rather than the default.

## One account over every asset

A single QCore account derives from the wallet seed and binds the signer and the encapsulation key into one identity with one Q1 address. It seals any asset's key material, a Bitcoin key, an Ethereum key, any chain, under its own encapsulation key, so a wallet turns its whole stored backup quantum secure through one seed derived account that the same recovery phrase restores.

## Key formats

- **Q1** is the public address, a Bech32m string over the SHA3-256 commitment of the public key.
- **Q2** is the secret export, a versioned and self describing blob of the secret material.

## How it fits the architecture

The work is a single rust crate `tw_pq` in the workspace beside `tw_keypair`. The classical side reuses `k256`, already in the workspace. The new dependencies are `fips204` and `fips203` for the two NIST schemes, `hkdf` and `sha3` for the derivation, and `bech32` for the Q1 address. The crate is library only and adds no dependency to any existing crate until that crate opts in.

```
   rust/
     tw_keypair/     existing classical keys
     tw_pq/          new, hybrid post quantum capability
       src/lib.rs    authentication, recovery, Q1 and Q2 formats
       src/kem.rs    confidentiality
       tests/        forty seven tests including the NIST ACVP known answers
```

## The switchover in order

Five steps, each independently reviewable, each leaving the tree green.

1. **The library.** Done and open in #4975. The three surfaces, both key formats, the conformance, the wasm build, and the benchmarks all live in the rust workspace now.
2. **Route the classical half through `tw_keypair`.** Replace the crate's own secp256k1 handling with the existing key type so there is one classical key path in the codebase rather than two.
3. **Surface it across the `TW*` C ABI.** Add the C entry points for generate, enable, sign, verify, encapsulate, and decapsulate so the C++ core and the language layers reach it.
4. **Generate the Swift, Kotlin, and TypeScript bindings.** Extend the existing binding generation over the new ABI so iOS, Android, and the extension gain the capability with no hand written glue.
5. **Expose the per account switch to the apps.** The app turns quantum security on for an account, and from then on the account signs, recovers, and encrypts under the hybrid scheme.

Steps two through five each want a maintainer in the loop so they land in wallet-core's own conventions. The author is ready to carry every one of them.

## Conformance

Key generation, signing and key encapsulation are checked byte for byte against the NIST ACVP known answers, with the vectors pinned to a fixed upstream commit. ML-DSA-65 keyGen and sigGen under FIPS 204 reproduce the exact keys and the exact deterministic signatures NIST publishes from NIST's own inputs, verification accepts the NIST signature and rejects a flipped byte, ML-KEM-768 keyGen and encapDecap under FIPS 203 reproduce the exact keys, ciphertext and shared secret, and SLH-DSA-SHA2-128s keyGen under FIPS 205 reproduces the exact keys from the NIST seeds. Forty seven tests in all cover the known answers, the signing and encapsulation round trips, opt in over an existing secp256k1 key with a recoverable post quantum key, deterministic recovery from the seed, the two key formats, the sealing of backup material and its recovery, and rejection of a changed message, a tampered classical part, a tampered post quantum part, a tampered ciphertext, a foreign account, a tampered sealed ciphertext, a tampered encapsulation, a wrong recipient, short entropy, a short master seed, an oversized context past the FIPS limit, and an unknown seal version.

## Side channel posture

The post quantum schemes come from the fips203, fips204 and fips205 crates and keep their secret dependent paths in constant time, including the ML-KEM implicit rejection. The classical half signs and runs ECDH through k256, which carries the crypto bigint timing advisory RUSTSEC-2026-0387. That advisory is shared with the rest of wallet-core, which pins the same k256 line, so it is tracked at the workspace level and recorded in deny.toml rather than forked for this crate alone. Until a quantum computer exists the classical key is still load bearing, so the advisory is recorded openly rather than buried.

## Performance

Release build, single core, Apple arm64.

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

## Compatibility and rollback

An account that never opts in is untouched. An account that opts in still carries its classical key and still produces the classical signature, so turning the switch back off returns it to exactly today's behavior with no loss. The classical transaction format does not change, and the post quantum material travels in a versioned envelope so a future scheme slots in without breaking the old one.

## Reference implementation

All of the above is open for review in #4975, built and passing in the wallet-core workspace as submitted.

## Author

Authored by Paul O'Neil, founder of Quantova, at github.com/paul-o-neil.
