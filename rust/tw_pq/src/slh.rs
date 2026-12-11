// SPDX-License-Identifier: Apache-2.0

//! Hash based hybrid signing, secp256k1 with SLH-DSA-SHA2-128s under FIPS 205.
//!
//! This is the second post quantum signer, a hash based foundation beside the lattice one, so the
//! wallet can sign and verify for any quantum secure asset whichever family it trusts. It carries
//! scheme id three and verifies under the same both must pass rule as the lattice signer. If the
//! lattice assumption ever falls the hash based signer still stands.

use crate::{hkdf32, hkdf_retry, DetRng, Error};
use bech32::{Bech32m, Hrp};
use fips205::slh_dsa_sha2_128s as slh;
use fips205::traits::{SerDes, Signer, Verifier};
use hkdf::Hkdf;
use k256::ecdsa::signature::{Signer as _, Verifier as _};
use k256::ecdsa::{Signature as EcdsaSig, SigningKey, VerifyingKey};
use sha3::{Digest, Sha3_256};
use zeroize::Zeroize;

pub const ALG_SECP256K1_SLHDSA128S: u16 = 3;
const SLH_CTX: &[u8] = b"QCore/slh/v1";
const ENVELOPE_VERSION: u8 = 1;
const CLASSICAL_PK_LEN: usize = 33;
const CLASSICAL_SIG_LEN: usize = 64;

/// A wallet account that signs with a classical key and the hash based SLH-DSA key together.
pub struct SlhAccount {
    classical: SigningKey,
    pq_sk: slh::PrivateKey,
    pq_pk: slh::PublicKey,
}

/// The public half a verifier checks an SLH-DSA hybrid signature against.
pub struct SlhPublicKey {
    classical: VerifyingKey,
    pq_pk: slh::PublicKey,
}

impl SlhAccount {
    /// Derive the account from the wallet seed. The classical key is the same secp256k1 identity the
    /// lattice account uses, and the SLH-DSA key comes from its own domain separated path.
    pub fn from_seed(master_seed: &[u8], index: u32) -> Result<Self, Error> {
        if master_seed.len() < crate::MIN_SEED_LEN {
            return Err(Error::Entropy);
        }
        let classical = {
            let mut key =
                SigningKey::from_slice(&hkdf32(master_seed, b"QCore/secp256k1/v1", index)).ok();
            let mut retry: u32 = 0;
            while key.is_none() {
                retry += 1;
                key = SigningKey::from_slice(&hkdf_retry(
                    master_seed,
                    b"QCore/secp256k1-retry/v1",
                    index,
                    retry,
                ))
                .ok();
            }
            key.expect("the retry loop exits only with a key")
        };
        let mut xi = [0u8; 64];
        let mut info = b"QCore/slh-dsa-128s/v1".to_vec();
        info.extend_from_slice(&index.to_be_bytes());
        Hkdf::<Sha3_256>::new(None, master_seed)
            .expand(&info, &mut xi)
            .expect("64 bytes is within the HKDF output limit");
        let keys = slh::try_keygen_with_rng(&mut DetRng::new(&xi));
        xi.zeroize();
        let (pq_pk, pq_sk) = keys.map_err(|_| Error::Keygen)?;
        Ok(Self {
            classical,
            pq_sk,
            pq_pk,
        })
    }

    pub fn public_key(&self) -> SlhPublicKey {
        SlhPublicKey {
            classical: *self.classical.verifying_key(),
            pq_pk: self.pq_pk.clone(),
        }
    }

    /// Sign a message with caller entropy under the QCore hash based context, scheme id three.
    pub fn sign_with_entropy(&self, entropy: &[u8], message: &[u8]) -> Result<Vec<u8>, Error> {
        self.sign_with_entropy_context(entropy, message, SLH_CTX)
    }

    /// Sign with caller entropy under a caller chosen context.
    pub fn sign_with_entropy_context(
        &self,
        entropy: &[u8],
        message: &[u8],
        context: &[u8],
    ) -> Result<Vec<u8>, Error> {
        let mut seed = crate::expand_entropy(entropy)?;
        let classical: EcdsaSig = self.classical.sign(message);
        let pq = self
            .pq_sk
            .try_sign_with_rng(&mut DetRng::new(&seed), message, context, true)
            .map_err(|_| Error::Sign);
        seed.zeroize();
        Ok(encode(&classical.to_bytes(), &pq?))
    }
}

impl SlhPublicKey {
    pub fn to_bytes(&self) -> Vec<u8> {
        encode(
            self.classical.to_sec1_bytes().as_ref(),
            &self.pq_pk.clone().into_bytes(),
        )
    }

    pub fn from_bytes(bytes: &[u8]) -> Result<Self, Error> {
        let (classical_raw, pq_raw) = decode(bytes)?;
        let classical = VerifyingKey::from_sec1_bytes(classical_raw).map_err(|_| Error::Decode)?;
        let pq_arr = <[u8; slh::PK_LEN]>::try_from(pq_raw).map_err(|_| Error::Decode)?;
        let pq_pk = slh::PublicKey::try_from_bytes(pq_arr).map_err(|_| Error::Decode)?;
        Ok(Self { classical, pq_pk })
    }

    /// The Quantova Q1 address for this hash based account.
    pub fn q1_address(&self) -> String {
        let digest = Sha3_256::digest(self.to_bytes());
        let hrp = Hrp::parse("q1").expect("q1 is a valid hrp");
        bech32::encode::<Bech32m>(hrp, &digest).expect("address encoding never fails")
    }
}

/// Verify an SLH-DSA hybrid signature under the QCore hash based context. Both the classical and the
/// hash based part must pass.
pub fn verify(public_key: &SlhPublicKey, message: &[u8], envelope: &[u8]) -> Result<bool, Error> {
    verify_with_context(public_key, message, envelope, SLH_CTX)
}

/// Verify under a caller chosen context. The context must match the one the signature was made under.
pub fn verify_with_context(
    public_key: &SlhPublicKey,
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
    let pq_ok = match <&[u8; slh::SIG_LEN]>::try_from(pq_raw) {
        Ok(arr) => public_key.pq_pk.verify(message, arr, context),
        Err(_) => false,
    };
    Ok(classical_ok && pq_ok)
}

fn encode(classical: &[u8], pq: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(5 + classical.len() + pq.len());
    out.push(ENVELOPE_VERSION);
    out.extend_from_slice(&ALG_SECP256K1_SLHDSA128S.to_be_bytes());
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
    if alg != ALG_SECP256K1_SLHDSA128S {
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

/// Sizes a caller can budget for, from FIPS 205 and the compressed secp256k1 encodings.
pub mod sizes {
    use super::*;
    pub const PQ_PUBLIC_KEY: usize = slh::PK_LEN;
    pub const PQ_SIGNATURE: usize = slh::SIG_LEN;
    pub const CLASSICAL_PUBLIC_KEY: usize = CLASSICAL_PK_LEN;
    pub const CLASSICAL_SIGNATURE: usize = CLASSICAL_SIG_LEN;
}
