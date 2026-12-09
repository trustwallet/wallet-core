// SPDX-License-Identifier: Apache-2.0

//! Quantova QCore, the post quantum treatment for Trust Wallet Core.
//!
//! Authored by Paul O'Neil, founder of Quantova.
//!
//! It covers the three quantum exposed surfaces of a wallet as opt in, hybrid capabilities that
//! change no existing flow.
//!
//! - authenticate, a hybrid secp256k1 and ML-DSA-65 signer under FIPS 204 ([`HybridAccount`])
//! - recover, the post quantum key derives from the existing wallet seed, nothing new to back up
//!   ([`HybridAccount::from_seed`])
//! - encrypt, a hybrid secp256k1 and ML-KEM-768 key encapsulation under FIPS 203, with authenticated
//!   sealing of backup and recovery material ([`kem`], [`seal`])
//!
//! A second signer stands beside the lattice one for assets that prefer a hash based foundation,
//! secp256k1 with SLH-DSA-SHA2-128s under FIPS 205 ([`slh`]), and [`account::QCoreAccount`] binds the
//! signer and the encapsulation key into one seed derived identity that seals any asset's key material.
//!
//! Keys carry Quantova formats, a Q1 address for the public side and a Q2 blob for the secret side.
//! Entropy comes from the caller, so the crate carries no `getrandom` of its own and builds for
//! native, mobile and wasm targets. The post quantum core is pluggable and in production binds to
//! Quantova QCore.

use bech32::{Bech32m, Hrp};
use fips204::ml_dsa_65;
use fips204::traits::{KeyGen, SerDes, Signer, Verifier};
use hkdf::Hkdf;
use k256::ecdsa::signature::{Signer as _, Verifier as _};
use k256::ecdsa::{Signature as EcdsaSig, SigningKey, VerifyingKey};
use rand_core::{CryptoRng, CryptoRngCore, RngCore};
use sha3::digest::{ExtendableOutput, Update, XofReader};
use sha3::{Digest, Sha3_256, Shake256, Shake256Reader};
use zeroize::{Zeroize, Zeroizing};

pub mod account;
pub mod kem;
pub mod seal;
pub mod slh;

pub const ALG_SECP256K1_MLDSA65: u16 = 1;
const ENVELOPE_VERSION: u8 = 1;
const CLASSICAL_PK_LEN: usize = 33;
const CLASSICAL_SIG_LEN: usize = 64;
const Q2_MAGIC: [u8; 2] = *b"Q2";
const SIGN_CTX: &[u8] = b"QCore/sign/v1";

#[derive(Debug, PartialEq)]
pub enum Error {
    Decode,
    Keygen,
    Sign,
    Kem,
    Seal,
    Entropy,
    UnknownAlgorithm(u16),
    UnknownVersion(u8),
}

/// A deterministic cryptographic generator, a SHAKE256 stream seeded from a wallet seed or caller
/// entropy. It never runs dry and never zero fills, so a draw of any length keeps full strength.
pub(crate) struct DetRng {
    reader: Shake256Reader,
}
impl DetRng {
    pub(crate) fn new(seed: &[u8]) -> Self {
        let mut xof = Shake256::default();
        xof.update(b"QCore/det-rng/v1");
        xof.update(seed);
        Self {
            reader: xof.finalize_xof(),
        }
    }
}
impl RngCore for DetRng {
    fn next_u32(&mut self) -> u32 {
        let mut b = [0u8; 4];
        self.fill_bytes(&mut b);
        u32::from_le_bytes(b)
    }
    fn next_u64(&mut self) -> u64 {
        let mut b = [0u8; 8];
        self.fill_bytes(&mut b);
        u64::from_le_bytes(b)
    }
    fn fill_bytes(&mut self, dest: &mut [u8]) {
        self.reader.read(dest);
    }
    fn try_fill_bytes(&mut self, dest: &mut [u8]) -> Result<(), rand_core::Error> {
        self.fill_bytes(dest);
        Ok(())
    }
}
impl CryptoRng for DetRng {}

/// HKDF with SHA3-256, Quantova's hash, expanding domain separated key material from a wallet seed.
pub(crate) fn hkdf32(master_seed: &[u8], label: &[u8], account: u32) -> [u8; 32] {
    let mut info = Vec::with_capacity(label.len() + 4);
    info.extend_from_slice(label);
    info.extend_from_slice(&account.to_be_bytes());
    let hk = Hkdf::<Sha3_256>::new(None, master_seed);
    let mut out = [0u8; 32];
    hk.expand(&info, &mut out)
        .expect("32 bytes is within the HKDF output limit");
    out
}

/// Derive a retry draw for a key that failed the scalar order check. The retry label and its own
/// counter keep this out of any account's first draw namespace, so two accounts cannot share a key.
pub(crate) fn hkdf_retry(master_seed: &[u8], label: &[u8], account: u32, retry: u32) -> [u8; 32] {
    let mut info = Vec::with_capacity(label.len() + 8);
    info.extend_from_slice(label);
    info.extend_from_slice(&account.to_be_bytes());
    info.extend_from_slice(&retry.to_be_bytes());
    let mut out = [0u8; 32];
    Hkdf::<Sha3_256>::new(None, master_seed)
        .expand(&info, &mut out)
        .expect("32 bytes is within the HKDF output limit");
    out
}

/// Condition caller entropy into a full, non degenerate 64 byte seed. Short entropy is rejected so a
/// derived key cannot be predictable, and every supplied byte feeds the expansion so none is lost.
pub(crate) fn expand_entropy(entropy: &[u8]) -> Result<[u8; 64], Error> {
    if entropy.len() < 32 {
        return Err(Error::Entropy);
    }
    let mut out = [0u8; 64];
    Hkdf::<Sha3_256>::new(None, entropy)
        .expand(b"QCore/entropy/v1", &mut out)
        .expect("64 bytes is within the HKDF output limit");
    Ok(out)
}

/// The shortest master seed a derivation accepts. A BIP-39 seed is longer, and anything under this
/// carries too little entropy to stand behind a key, so a short or empty seed is rejected.
pub(crate) const MIN_SEED_LEN: usize = 16;

/// A wallet account that signs with both a classical and a post quantum key.
pub struct HybridAccount {
    classical: SigningKey,
    pq_sk: ml_dsa_65::PrivateKey,
    pq_pk: ml_dsa_65::PublicKey,
}

/// The public half an account publishes and a verifier checks against.
pub struct HybridPublicKey {
    classical: VerifyingKey,
    pq_pk: ml_dsa_65::PublicKey,
}

impl HybridAccount {
    /// A fresh random account, entropy from the caller's generator. Unlike [`Self::from_seed`] and
    /// [`Self::enable_on`] it derives from no seed, so it cannot be recovered from a mnemonic. The
    /// caller must persist its Q2 blob to restore it.
    pub fn generate<R: CryptoRngCore>(rng: &mut R) -> Result<Self, Error> {
        let classical = SigningKey::random(rng);
        let (pq_pk, pq_sk) = ml_dsa_65::KG::try_keygen_with_rng(rng).map_err(|_| Error::Keygen)?;
        Ok(Self {
            classical,
            pq_sk,
            pq_pk,
        })
    }

    /// Turn quantum security on for an account that already holds a secp256k1 key, keeping that key.
    /// The post quantum key derives deterministically from that same secret through a hardened QCore
    /// path, so restoring the classical key from the mnemonic reproduces the identical post quantum
    /// key and Q1 address with nothing new to back up. There is no generator input, so the result is
    /// the same every time for a given key.
    pub fn enable_on(classical_secret: &[u8]) -> Result<Self, Error> {
        let classical = SigningKey::from_slice(classical_secret).map_err(|_| Error::Decode)?;
        let mut xi = hkdf32(classical_secret, b"QCore/ml-dsa-65-enable/v1", 0);
        let keys = ml_dsa_65::KG::try_keygen_with_rng(&mut DetRng::new(&xi));
        xi.zeroize();
        let (pq_pk, pq_sk) = keys.map_err(|_| Error::Keygen)?;
        Ok(Self {
            classical,
            pq_sk,
            pq_pk,
        })
    }

    /// Derive the whole account from the wallet seed. The classical and post quantum keys take
    /// separate hardened paths of the one seed, so the same mnemonic recovers both. A seed shorter
    /// than [`MIN_SEED_LEN`] is rejected.
    pub fn from_seed(master_seed: &[u8], account: u32) -> Result<Self, Error> {
        if master_seed.len() < MIN_SEED_LEN {
            return Err(Error::Entropy);
        }
        let classical = {
            let mut key =
                SigningKey::from_slice(&hkdf32(master_seed, b"QCore/secp256k1/v1", account)).ok();
            let mut retry: u32 = 0;
            while key.is_none() {
                retry += 1;
                key = SigningKey::from_slice(&hkdf_retry(
                    master_seed,
                    b"QCore/secp256k1-retry/v1",
                    account,
                    retry,
                ))
                .ok();
            }
            key.expect("the retry loop exits only with a key")
        };
        let mut xi = hkdf32(master_seed, b"QCore/ml-dsa-65/v1", account);
        let keys = ml_dsa_65::KG::try_keygen_with_rng(&mut DetRng::new(&xi));
        xi.zeroize();
        let (pq_pk, pq_sk) = keys.map_err(|_| Error::Keygen)?;
        Ok(Self {
            classical,
            pq_sk,
            pq_pk,
        })
    }

    pub fn public_key(&self) -> HybridPublicKey {
        HybridPublicKey {
            classical: *self.classical.verifying_key(),
            pq_pk: self.pq_pk.clone(),
        }
    }

    /// Sign a message under the QCore domain context, producing the self describing envelope both
    /// parts live in. The context binds the signature so it cannot be lifted into another use.
    pub fn sign<R: CryptoRngCore>(&self, rng: &mut R, message: &[u8]) -> Result<Vec<u8>, Error> {
        self.sign_with_context(rng, message, SIGN_CTX)
    }

    /// Sign under a caller chosen context, for binding a signature to a chain id or a purpose.
    pub fn sign_with_context<R: CryptoRngCore>(
        &self,
        rng: &mut R,
        message: &[u8],
        context: &[u8],
    ) -> Result<Vec<u8>, Error> {
        let classical: EcdsaSig = self.classical.sign(message);
        let pq = self
            .pq_sk
            .try_sign_with_rng(rng, message, context)
            .map_err(|_| Error::Sign)?;
        Ok(encode(&classical.to_bytes(), &pq))
    }

    /// Sign with caller entropy, for a host with no generator. A fixed entropy gives a fixed signature.
    pub fn sign_with_entropy(&self, entropy: &[u8], message: &[u8]) -> Result<Vec<u8>, Error> {
        self.sign_with_entropy_context(entropy, message, SIGN_CTX)
    }

    /// Sign with caller entropy under a caller chosen context.
    pub fn sign_with_entropy_context(
        &self,
        entropy: &[u8],
        message: &[u8],
        context: &[u8],
    ) -> Result<Vec<u8>, Error> {
        let mut seed = expand_entropy(entropy)?;
        let out = self.sign_with_context(&mut DetRng::new(&seed), message, context);
        seed.zeroize();
        out
    }

    /// Export the secret material in the Quantova Q2 private key format. The transient copies of the
    /// secret made here are held in a zeroizing wrapper and wiped before the function returns. The
    /// returned blob carries the secret in the clear, so wiping it after use is the caller's duty.
    pub fn to_q2_secret(&self) -> Vec<u8> {
        let mut out = Vec::new();
        out.extend_from_slice(&Q2_MAGIC);
        out.push(ENVELOPE_VERSION);
        out.extend_from_slice(&ALG_SECP256K1_MLDSA65.to_be_bytes());
        let classical = Zeroizing::new(self.classical.to_bytes());
        let pq_sk = Zeroizing::new(self.pq_sk.clone().into_bytes());
        out.extend_from_slice(&classical[..]);
        out.extend_from_slice(&pq_sk[..]);
        out.extend_from_slice(&self.pq_pk.clone().into_bytes());
        out
    }

    /// Import a Q2 private key produced by [`to_q2_secret`]. The blob carries the post quantum
    /// public key alongside the secret, because FIPS 204 does not recompute it from the secret alone.
    pub fn from_q2_secret(bytes: &[u8]) -> Result<Self, Error> {
        let expected = 5 + 32 + ml_dsa_65::SK_LEN + ml_dsa_65::PK_LEN;
        if bytes.len() != expected || bytes[0..2] != Q2_MAGIC {
            return Err(Error::Decode);
        }
        if bytes[2] != ENVELOPE_VERSION {
            return Err(Error::UnknownVersion(bytes[2]));
        }
        let alg = u16::from_be_bytes([bytes[3], bytes[4]]);
        if alg != ALG_SECP256K1_MLDSA65 {
            return Err(Error::UnknownAlgorithm(alg));
        }
        let sk_end = 37 + ml_dsa_65::SK_LEN;
        let classical = SigningKey::from_slice(&bytes[5..37]).map_err(|_| Error::Decode)?;
        let mut sk_arr = [0u8; ml_dsa_65::SK_LEN];
        sk_arr.copy_from_slice(&bytes[37..sk_end]);
        let pq_sk = ml_dsa_65::PrivateKey::try_from_bytes(sk_arr).map_err(|_| Error::Decode)?;
        let mut pk_arr = [0u8; ml_dsa_65::PK_LEN];
        pk_arr.copy_from_slice(&bytes[sk_end..]);
        let pq_pk = ml_dsa_65::PublicKey::try_from_bytes(pk_arr).map_err(|_| Error::Decode)?;
        let account = Self {
            classical,
            pq_sk,
            pq_pk,
        };
        // FIPS 204 cannot derive the public key from the secret, so a sign and verify self test
        // rejects a spliced or corrupted pair instead of importing a key that never verifies.
        let probe = account
            .pq_sk
            .try_sign_with_rng(
                &mut DetRng::new(b"QCore/q2-self-test/v1"),
                b"QCore/q2-self-test",
                b"",
            )
            .map_err(|_| Error::Decode)?;
        if !account.pq_pk.verify(b"QCore/q2-self-test", &probe, b"") {
            return Err(Error::Decode);
        }
        Ok(account)
    }
}

impl HybridPublicKey {
    pub fn to_bytes(&self) -> Vec<u8> {
        encode(
            self.classical.to_sec1_bytes().as_ref(),
            &self.pq_pk.clone().into_bytes(),
        )
    }

    pub fn from_bytes(bytes: &[u8]) -> Result<Self, Error> {
        let (classical_raw, pq_raw) = decode(bytes)?;
        let classical = VerifyingKey::from_sec1_bytes(classical_raw).map_err(|_| Error::Decode)?;
        if pq_raw.len() != ml_dsa_65::PK_LEN {
            return Err(Error::Decode);
        }
        let mut pq_arr = [0u8; ml_dsa_65::PK_LEN];
        pq_arr.copy_from_slice(pq_raw);
        let pq_pk = ml_dsa_65::PublicKey::try_from_bytes(pq_arr).map_err(|_| Error::Decode)?;
        Ok(Self { classical, pq_pk })
    }

    /// The Quantova Q1 address for this account, a Bech32m string over the SHA3-256 commitment of
    /// the public key.
    pub fn q1_address(&self) -> String {
        let digest = Sha3_256::digest(self.to_bytes());
        let hrp = Hrp::parse("q1").expect("q1 is a valid hrp");
        bech32::encode::<Bech32m>(hrp, &digest).expect("address encoding never fails")
    }
}

/// Verify a hybrid signature under the QCore domain context. Both parts must pass, so one broken
/// assumption is not enough to forge.
pub fn verify(
    public_key: &HybridPublicKey,
    message: &[u8],
    envelope: &[u8],
) -> Result<bool, Error> {
    verify_with_context(public_key, message, envelope, SIGN_CTX)
}

/// Verify under a caller chosen context. The context must match the one the signature was made under.
pub fn verify_with_context(
    public_key: &HybridPublicKey,
    message: &[u8],
    envelope: &[u8],
    context: &[u8],
) -> Result<bool, Error> {
    let (classical_raw, pq_raw) = decode(envelope)?;
    if classical_raw.len() != CLASSICAL_SIG_LEN {
        return Ok(false);
    }
    let classical_sig = match EcdsaSig::from_slice(classical_raw) {
        Ok(s) => s,
        Err(_) => return Ok(false),
    };
    let classical_ok = public_key.classical.verify(message, &classical_sig).is_ok();
    let pq_ok = match <&[u8; ml_dsa_65::SIG_LEN]>::try_from(pq_raw) {
        Ok(arr) => public_key.pq_pk.verify(message, arr, context),
        Err(_) => false,
    };
    Ok(classical_ok && pq_ok)
}

fn encode(classical: &[u8], pq: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(5 + classical.len() + pq.len());
    out.push(ENVELOPE_VERSION);
    out.extend_from_slice(&ALG_SECP256K1_MLDSA65.to_be_bytes());
    out.extend_from_slice(&(classical.len() as u16).to_be_bytes());
    out.extend_from_slice(classical);
    out.extend_from_slice(&(pq.len() as u16).to_be_bytes());
    out.extend_from_slice(pq);
    out
}

fn decode(bytes: &[u8]) -> Result<(&[u8], &[u8]), Error> {
    if bytes.len() < 5 {
        return Err(Error::Decode);
    }
    if bytes[0] != ENVELOPE_VERSION {
        return Err(Error::UnknownVersion(bytes[0]));
    }
    let alg = u16::from_be_bytes([bytes[1], bytes[2]]);
    if alg != ALG_SECP256K1_MLDSA65 {
        return Err(Error::UnknownAlgorithm(alg));
    }
    let clen = u16::from_be_bytes([bytes[3], bytes[4]]) as usize;
    let c_end = 5 + clen;
    if bytes.len() < c_end + 2 {
        return Err(Error::Decode);
    }
    let plen = u16::from_be_bytes([bytes[c_end], bytes[c_end + 1]]) as usize;
    let p_end = c_end + 2 + plen;
    if bytes.len() != p_end {
        return Err(Error::Decode);
    }
    Ok((&bytes[5..c_end], &bytes[c_end + 2..p_end]))
}

/// Sizes a caller can budget for, from FIPS 204 and the compressed secp256k1 encodings.
pub mod sizes {
    use super::*;
    pub const PQ_PUBLIC_KEY: usize = ml_dsa_65::PK_LEN;
    pub const PQ_SIGNATURE: usize = ml_dsa_65::SIG_LEN;
    pub const CLASSICAL_PUBLIC_KEY: usize = CLASSICAL_PK_LEN;
    pub const CLASSICAL_SIGNATURE: usize = CLASSICAL_SIG_LEN;
}
