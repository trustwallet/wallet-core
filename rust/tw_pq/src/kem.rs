// SPDX-License-Identifier: Apache-2.0

//! Hybrid key encapsulation for the confidentiality surface, the sealing of backups and exported keys.
//!
//! A sender encapsulates to a recipient's hybrid public key and both sides reach the same shared
//! secret through a secp256k1 ECDH and an ML-KEM-768 encapsulation under FIPS 203. The two secrets
//! are bound with the ciphertext, the ephemeral key and the recipient static keys in the X-Wing shape, so the result is
//! transcript bound and stays private unless an elliptic curve break and a lattice break occur at
//! once. The [`crate::seal`] module turns that secret into authenticated sealing of backup and
//! recovery material.

use crate::{hkdf32, hkdf_retry, DetRng, Error};
use fips203::ml_kem_768;
use fips203::traits::{Decaps, Encaps, KeyGen, SerDes};
use hkdf::Hkdf;
use k256::ecdh::diffie_hellman;
use k256::{PublicKey, SecretKey};
use rand_core::CryptoRngCore;
use sha3::{Digest, Sha3_256};
use zeroize::Zeroize;

pub const ALG_SECP256K1_MLKEM768: u16 = 2;
const KEM_VERSION: u8 = 1;
const CLASSICAL_PK_LEN: usize = 33;

/// Exact length of an encapsulation envelope, so a sealed blob splits without parsing.
pub const ENVELOPE_LEN: usize = 3 + CLASSICAL_PK_LEN + ml_kem_768::CT_LEN;

pub struct HybridKem {
    classical: SecretKey,
    mlkem_dk: ml_kem_768::DecapsKey,
    mlkem_ek: ml_kem_768::EncapsKey,
}

pub struct HybridKemPublicKey {
    classical: PublicKey,
    mlkem_ek: ml_kem_768::EncapsKey,
}

impl HybridKem {
    pub fn generate<R: CryptoRngCore>(rng: &mut R) -> Result<Self, Error> {
        let classical = SecretKey::random(rng);
        let (mlkem_ek, mlkem_dk) =
            ml_kem_768::KG::try_keygen_with_rng(rng).map_err(|_| Error::Keygen)?;
        Ok(Self {
            classical,
            mlkem_dk,
            mlkem_ek,
        })
    }

    /// Derive the encryption keypair deterministically from the wallet seed, so it recovers from the
    /// same mnemonic as everything else.
    pub fn from_seed(master_seed: &[u8], account: u32) -> Result<Self, Error> {
        if master_seed.len() < crate::MIN_SEED_LEN {
            return Err(Error::Entropy);
        }
        let classical = {
            let mut key =
                SecretKey::from_slice(&hkdf32(master_seed, b"QCore/kem-secp256k1/v1", account))
                    .ok();
            let mut retry: u32 = 0;
            while key.is_none() {
                retry += 1;
                key = SecretKey::from_slice(&hkdf_retry(
                    master_seed,
                    b"QCore/kem-secp256k1-retry/v1",
                    account,
                    retry,
                ))
                .ok();
            }
            key.expect("the retry loop exits only with a key")
        };
        let mut dz = [0u8; 64];
        let mut info = b"QCore/ml-kem-768/v1".to_vec();
        info.extend_from_slice(&account.to_be_bytes());
        Hkdf::<Sha3_256>::new(None, master_seed)
            .expand(&info, &mut dz)
            .expect("64 within HKDF limit");
        let keys = ml_kem_768::KG::try_keygen_with_rng(&mut DetRng::new(&dz));
        dz.zeroize();
        let (mlkem_ek, mlkem_dk) = keys.map_err(|_| Error::Keygen)?;
        Ok(Self {
            classical,
            mlkem_dk,
            mlkem_ek,
        })
    }

    pub fn public_key(&self) -> HybridKemPublicKey {
        HybridKemPublicKey {
            classical: self.classical.public_key(),
            mlkem_ek: self.mlkem_ek.clone(),
        }
    }

    /// Decapsulate an envelope back to the shared secret.
    pub fn decapsulate(&self, envelope: &[u8]) -> Result<[u8; 32], Error> {
        let (eph_raw, ct_raw) = decode(envelope)?;
        let eph = PublicKey::from_sec1_bytes(eph_raw).map_err(|_| Error::Decode)?;
        let ss_c = diffie_hellman(self.classical.to_nonzero_scalar(), eph.as_affine());
        let ct_arr = <[u8; ml_kem_768::CT_LEN]>::try_from(ct_raw).map_err(|_| Error::Decode)?;
        let ct = ml_kem_768::CipherText::try_from_bytes(ct_arr).map_err(|_| Error::Decode)?;
        let ss_pq = self.mlkem_dk.try_decaps(&ct).map_err(|_| Error::Kem)?;
        let recip_classical = self.classical.public_key().to_sec1_bytes();
        let recip_ek = self.mlkem_ek.clone().into_bytes();
        Ok(combine(
            ss_c.raw_secret_bytes(),
            &ss_pq.into_bytes(),
            ct_raw,
            eph_raw,
            recip_classical.as_ref(),
            &recip_ek,
        ))
    }
}

impl HybridKemPublicKey {
    pub fn to_bytes(&self) -> Vec<u8> {
        let mut out = Vec::new();
        out.extend_from_slice(self.classical.to_sec1_bytes().as_ref());
        out.extend_from_slice(&self.mlkem_ek.clone().into_bytes());
        out
    }

    pub fn from_bytes(bytes: &[u8]) -> Result<Self, Error> {
        if bytes.len() != CLASSICAL_PK_LEN + ml_kem_768::EK_LEN {
            return Err(Error::Decode);
        }
        let classical =
            PublicKey::from_sec1_bytes(&bytes[..CLASSICAL_PK_LEN]).map_err(|_| Error::Decode)?;
        let mut ek = [0u8; ml_kem_768::EK_LEN];
        ek.copy_from_slice(&bytes[CLASSICAL_PK_LEN..]);
        let mlkem_ek = ml_kem_768::EncapsKey::try_from_bytes(ek).map_err(|_| Error::Decode)?;
        Ok(Self {
            classical,
            mlkem_ek,
        })
    }

    /// Encapsulate to this public key, returning the envelope a recipient decapsulates and the
    /// shared secret the sender uses now.
    pub fn encapsulate<R: CryptoRngCore>(&self, rng: &mut R) -> Result<(Vec<u8>, [u8; 32]), Error> {
        let eph = SecretKey::random(rng);
        let ss_c = diffie_hellman(eph.to_nonzero_scalar(), self.classical.as_affine());
        let (ss_pq, ct) = self
            .mlkem_ek
            .try_encaps_with_rng(rng)
            .map_err(|_| Error::Kem)?;
        let ct_bytes = ct.into_bytes();
        let eph_pk = eph.public_key().to_sec1_bytes();
        let recip_classical = self.classical.to_sec1_bytes();
        let recip_ek = self.mlkem_ek.clone().into_bytes();
        let secret = combine(
            ss_c.raw_secret_bytes(),
            &ss_pq.into_bytes(),
            &ct_bytes,
            eph_pk.as_ref(),
            recip_classical.as_ref(),
            &recip_ek,
        );
        let envelope = encode(eph_pk.as_ref(), &ct_bytes);
        Ok((envelope, secret))
    }
}

/// Bind both shared secrets with the ML-KEM ciphertext, the ephemeral key and the recipient static
/// keys, the X-Wing shape, so the secret is transcript bound and non malleable, not a bare concatenation.
#[allow(clippy::too_many_arguments)]
fn combine(
    ss_classical: &[u8],
    ss_pq: &[u8],
    ct_mlkem: &[u8],
    eph_classical_pk: &[u8],
    recip_classical_pk: &[u8],
    recip_mlkem_ek: &[u8],
) -> [u8; 32] {
    let mut h = Sha3_256::new();
    h.update(b"QCore/x-wing-kem/v1");
    h.update(ss_pq);
    h.update(ss_classical);
    h.update(ct_mlkem);
    h.update(eph_classical_pk);
    h.update(recip_classical_pk);
    h.update(recip_mlkem_ek);
    h.finalize().into()
}

fn encode(eph_classical_pk: &[u8], ct: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(3 + eph_classical_pk.len() + ct.len());
    out.push(KEM_VERSION);
    out.extend_from_slice(&ALG_SECP256K1_MLKEM768.to_be_bytes());
    out.extend_from_slice(eph_classical_pk);
    out.extend_from_slice(ct);
    out
}

fn decode(bytes: &[u8]) -> Result<(&[u8], &[u8]), Error> {
    let want = 3 + CLASSICAL_PK_LEN + ml_kem_768::CT_LEN;
    if bytes.len() != want {
        return Err(Error::Decode);
    }
    if bytes[0] != KEM_VERSION {
        return Err(Error::UnknownVersion(bytes[0]));
    }
    let alg = u16::from_be_bytes([bytes[1], bytes[2]]);
    if alg != ALG_SECP256K1_MLKEM768 {
        return Err(Error::UnknownAlgorithm(alg));
    }
    let eph_end = 3 + CLASSICAL_PK_LEN;
    Ok((&bytes[3..eph_end], &bytes[eph_end..]))
}
