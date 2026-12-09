// SPDX-License-Identifier: Apache-2.0

//! Authenticated sealing of backup and recovery material, the secrets that leave the device.
//!
//! Encapsulate a fresh secret to the recipient hybrid key, derive an AES-256-GCM-SIV key and nonce
//! from it over SHA3, encrypt with the encapsulation bound as associated data. The cipher is nonce
//! misuse resistant, so if a host ever drives two seals from the same entropy the worst case is that
//! equal backups look equal, never a key loss or a forgery. A harvested backup stays shut unless
//! secp256k1 and ML-KEM-768 both fall.

use crate::kem::{HybridKem, HybridKemPublicKey, ENVELOPE_LEN};
use crate::Error;
use aes_gcm_siv::aead::{Aead, Payload};
use aes_gcm_siv::{Aes256GcmSiv, Key, KeyInit, Nonce};
use hkdf::Hkdf;
use rand_core::CryptoRngCore;
use sha3::Sha3_256;
use zeroize::{Zeroize, Zeroizing};

const SEAL_VERSION: u8 = 1;

/// Key and nonce from the hybrid secret. The cipher is misuse resistant, so a repeated secret is not fatal.
fn key_and_nonce(shared: &[u8; 32]) -> (Zeroizing<[u8; 32]>, [u8; 12]) {
    let hk = Hkdf::<Sha3_256>::from_prk(shared).expect("a 32 byte prk is valid for SHA3-256");
    let mut okm = Zeroizing::new([0u8; 44]);
    hk.expand(b"QCore/backup-seal/v1", &mut okm[..])
        .expect("44 bytes is within the HKDF output limit");
    let mut key = Zeroizing::new([0u8; 32]);
    let mut nonce = [0u8; 12];
    key.copy_from_slice(&okm[..32]);
    nonce.copy_from_slice(&okm[32..]);
    (key, nonce)
}

/// Seal material to a recipient. One self contained blob of version, encapsulation and tagged ciphertext.
pub fn seal<R: CryptoRngCore>(
    recipient: &HybridKemPublicKey,
    plaintext: &[u8],
    rng: &mut R,
) -> Result<Vec<u8>, Error> {
    let (envelope, shared) = recipient.encapsulate(rng)?;
    let (key, nonce) = key_and_nonce(&shared);
    let cipher = Aes256GcmSiv::new(Key::<Aes256GcmSiv>::from_slice(&key[..]));
    let mut header = Vec::with_capacity(1 + envelope.len());
    header.push(SEAL_VERSION);
    header.extend_from_slice(&envelope);
    let ct = cipher
        .encrypt(
            Nonce::from_slice(&nonce),
            Payload {
                msg: plaintext,
                aad: &header,
            },
        )
        .map_err(|_| Error::Seal)?;
    let mut out = Vec::with_capacity(header.len() + ct.len());
    out.extend_from_slice(&header);
    out.extend_from_slice(&ct);
    Ok(out)
}

/// Seal with caller supplied entropy, so a host with no generator can seal over the C ABI and a
/// fixed entropy gives a fixed blob.
pub fn seal_with_entropy(
    recipient: &HybridKemPublicKey,
    plaintext: &[u8],
    entropy: &[u8],
) -> Result<Vec<u8>, Error> {
    let mut seed = crate::expand_entropy(entropy)?;
    let out = seal(recipient, plaintext, &mut crate::DetRng::new(&seed));
    seed.zeroize();
    out
}

/// Open a sealed blob. A tampered ciphertext, a tampered encapsulation or the wrong recipient fails closed.
pub fn open(recipient: &HybridKem, sealed: &[u8]) -> Result<Vec<u8>, Error> {
    let header_len = 1 + ENVELOPE_LEN;
    if sealed.len() < header_len || sealed[0] != SEAL_VERSION {
        return Err(Error::Decode);
    }
    let header = &sealed[..header_len];
    let envelope = &sealed[1..header_len];
    let ct = &sealed[header_len..];
    let shared = recipient.decapsulate(envelope)?;
    let (key, nonce) = key_and_nonce(&shared);
    let cipher = Aes256GcmSiv::new(Key::<Aes256GcmSiv>::from_slice(&key[..]));
    cipher
        .decrypt(
            Nonce::from_slice(&nonce),
            Payload {
                msg: ct,
                aad: header,
            },
        )
        .map_err(|_| Error::Seal)
}
