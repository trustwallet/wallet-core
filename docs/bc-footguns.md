# BC Footguns

Known backward-compatibility constraints for WalletCore. Every entry records a real incident or investigated risk so future audits can skip re-deriving it.

---

## TWStoredKeyFixEncryption return type (PR #4787, 2026-06)

`TWStoredKeyFixEncryption` changed return type from `bool` to `struct TWResultVoid*`.
Old compiled binaries reading the return as `bool` will always see `true` (pointer ≠ 0),
causing a silent no-op when the password is wrong. No keystore data is corrupted.

**Rule:** Any future change to a `TW*` function's return type (bool → pointer, pointer → enum, etc.)
is a C ABI breaking change and requires a version bump + release note entry.
---

## Scrypt `dklen` is rejected unless 32 at load (PR #4897, 2026-09)

`ScryptParameters::validate()` requires `desiredKeyLength == 32` and runs from the JSON
constructor. wallet-core has only ever written 32 (`a4223c31f`, 2019), but `decrypt()` never reads
`dklen` and the MAC window `dk[16:32]` is prefix-consistent under scrypt, so a third-party file
declaring `dklen > 32` decrypted before this PR and is rejected at load after it. No known emitter
writes another value; ethers.js derives 64 but writes 32.

**Rule:** any further tightening of `kdfparams` must distinguish "wallet-core never wrote it" from
"no third-party file decrypts with it". Only the second makes a load-time rejection safe. If a
`dklen > 32` emitter is ever found, relax to `>= 32` at read and normalize to 32 on write.

---

## nlohmann integer storage types (PR #4897, 2026-09)

nlohmann stores a non-negative integer parsed from text as `number_unsigned`, but a value
assigned in memory from a signed literal (`j["n"] = 16384`) as `number_integer`. A check written as
`is_number_unsigned()` rejects the in-memory form while accepting the same document after a
`dump()`/`parse()` round trip. Use `Keystore/JsonParsing.h` (`parseUnsigned` / `parseU32`), which
accepts both and rejects negatives, floats, strings, booleans and null.

---

## Scrypt cost parameters are capped at load (PR #4899, 2026-11)

`ScryptParameters::validate()` now also rejects `log2(n) >= 19 * r`, total scrypt memory
`128*r*n + 128*r*p + 256*r + 64 > 512 MiB` (`maxScryptMemory`), and `n * r * p > 2^25`
(`maxScryptWork`, 16x the Standard preset, ~16 s to open). Before, only the 4 GiB `uint32_t`
overflow bound applied, so a third-party file with larger parameters decrypted before this PR and
fails to load after it. This breaks the rule above on purpose: the caps exist to stop an imported
file from forcing a multi-GiB allocation or hours of CPU, and no cap can do that without rejecting
some file that used to open. Boundary shapes: `n=2^18, r=8, p=1` (Standard, geth, `livepeer.json`)
and `n=2^18, r=1, p=8` pass; `n=2^19, r=8, p=1` (needs just over 512 MiB) and `n=2^19, r=1` are
rejected. The memory sum covers `B` and `XY` as well as `V`, since `n=2, r=1, p=33554431` has a tiny
`V` but a 4 GiB `B`.

`EncryptedPayload` re-runs `validate()` before encrypting, so a caller that builds `ScryptParameters`
by hand with such values now gets `std::invalid_argument`. The preset levels (minimal, weak,
standard) are all well inside the caps, so `StoredKey::create*` is unaffected.

**Rule:** the 512 MiB and 2^25 limits are the new contract. Raise them only if a real emitter above
them turns up, and raise the work and memory caps together, because each alone leaves the other
as the way in. Do not tighten them: the Standard preset already uses half of the memory cap.

---

## WASM null returns don't trap (PR #4950, 2026-11)

In WebAssembly, address 0 is ordinary readable memory, so dereferencing a null `TWString*`,
`TWData*` or object pointer does not crash the way it does natively. Before #4950 the embind
bindings ignored `_Nullable`, and a failing call did whatever the bytes at address 0 led to:
`Base32.decode("!!!")` aborted the module, `EthereumAbi.getFunctionSignature("not an abi")`
returned `""`, `storedKey.account(99)` returned a wrapper whose `.address()` was `""`, and
`accountForCoin(coin, null)` went out of bounds. JS callers could have depended on the silent
empty values, so #4950 (all `_Nullable` returns → JS `null`, `.d.ts` typed `T | null`) is a
breaking change for the npm package even though it only fixes crashes and garbage.

**Rule:** a `_Nullable` C return must map to JS `null` in the WASM bindings, never to an empty
value, and the generated `.d.ts` must say `| null`. Making an existing `TW*` function `_Nullable`
(or changing how the bindings surface null) changes the JS runtime behavior and TypeScript types
of that function, so treat it as a breaking change for the npm package and list it in the
release notes. Native tests will not catch it: check the WASM tests too.

---

## Ed25519 non-hardened steps used to be skipped silently (PR #4797, 2026-12)

Before #4797, `HDWallet::getNode` ignored the return value of `hdnode_private_ckd`. On curves
without params (`ed25519`, `ed25519-blake2b-nano`, `curve25519`), `hdnode_private_ckd_bip32`
returns 0 on a non-hardened step *before changing the node*, so that step was silently skipped.
The defaults for Everscale (`m/44'/396'/0'/0/0`, `bca52a880`, 2022-08), Hedera
(`m/44'/3030'/0'/0'/0`, `b59b97c76`, 2022-11) and IOST (`m/44'/899'/0'/0/0`, `3769f31b7`, 2023-06)
relied on this, and those paths are stored in users' keystores. Custom Ed25519 paths added through
`AddAccountDerivation` can carry non-hardened steps too.

#4797 now fails such derivations, and fixes stored paths in `StoredKey::loadJson`
(`removeNonHardenedEd25519Indices`): every load and import removes the non-hardened steps, and the
next save writes the fixed paths. A first draft used an opt-in `TWStoredKeyFixDerivationPaths`
instead; it was dropped before release because the bundled Swift `KeyStore` and WASM keystore never
call `Fix*` methods, and they report a null private key as an invalid password.

**Rule:** derivation that now fails on a stored path must be fixed on load, not by an opt-in `Fix*`
call. Removing non-hardened steps on these curves gives exactly the old key, so it is safe to do on
load. Do not remove that call from `loadJson` while 4.10.x keystores can still be restored from
backups. What load cannot fix stays a risk: paths stored in app databases and passed to
`TWHDWalletGetKey*` or `AddAccountDerivation` at runtime, and `TWHDWalletGetDerivedKey`, which
always returns null on Ed25519 coins. Confirm with the app teams before making these stricter.
