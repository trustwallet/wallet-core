// SPDX-License-Identifier: Apache-2.0

//! Byte exact conformance to the NIST ACVP known answers. Feeding the NIST seed to the generator
//! reproduces the exact keys NIST publishes, for ML-DSA-65 under FIPS 204 and ML-KEM-768 under
//! FIPS 203.

use fips203::ml_kem_768;
use fips203::traits::{Decaps, Encaps, KeyGen as KemKeyGen, SerDes as KemSerDes};
use fips204::ml_dsa_65;
use fips204::traits::{KeyGen as DsaKeyGen, SerDes as DsaSerDes, Signer, Verifier};
use rand_core::{CryptoRng, RngCore};

struct SeedRng {
    seed: Vec<u8>,
    pos: usize,
}
impl SeedRng {
    fn new(seed: Vec<u8>) -> Self {
        Self { seed, pos: 0 }
    }
}
impl RngCore for SeedRng {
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
        for b in dest.iter_mut() {
            *b = if self.pos < self.seed.len() {
                let v = self.seed[self.pos];
                self.pos += 1;
                v
            } else {
                0
            };
        }
    }
    fn try_fill_bytes(&mut self, dest: &mut [u8]) -> Result<(), rand_core::Error> {
        self.fill_bytes(dest);
        Ok(())
    }
}
impl CryptoRng for SeedRng {}

fn hex(s: &str) -> Vec<u8> {
    (0..s.len())
        .step_by(2)
        .map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap())
        .collect()
}

// An empty message or context is written as a single dash in the vector file.
fn opt(s: &str) -> Vec<u8> {
    if s == "-" {
        Vec::new()
    } else {
        hex(s)
    }
}

#[test]
fn ml_dsa_65_keygen_matches_nist_acvp() {
    let data = include_str!("vectors/mldsa65_keygen_acvp.txt");
    let mut checked = 0;
    for line in data
        .lines()
        .filter(|l| !l.starts_with('#') && !l.trim().is_empty())
    {
        let mut f = line.split_whitespace();
        let tc = f.next().unwrap();
        let seed = hex(f.next().unwrap());
        let pk_exp = hex(f.next().unwrap());
        let sk_exp = hex(f.next().unwrap());
        let (pk, sk) = ml_dsa_65::KG::try_keygen_with_rng(&mut SeedRng::new(seed)).unwrap();
        assert_eq!(
            pk.into_bytes().as_ref(),
            pk_exp.as_slice(),
            "pk mismatch tc {tc}"
        );
        assert_eq!(
            sk.into_bytes().as_ref(),
            sk_exp.as_slice(),
            "sk mismatch tc {tc}"
        );
        checked += 1;
    }
    assert!(checked >= 3, "ran {checked} ML-DSA-65 known answer cases");
}

#[test]
fn ml_kem_768_keygen_matches_nist_acvp() {
    let data = include_str!("vectors/mlkem768_keygen_acvp.txt");
    let mut checked = 0;
    for line in data
        .lines()
        .filter(|l| !l.starts_with('#') && !l.trim().is_empty())
    {
        let mut f = line.split_whitespace();
        let tc = f.next().unwrap();
        let d = hex(f.next().unwrap());
        let z = hex(f.next().unwrap());
        let ek_exp = hex(f.next().unwrap());
        let dk_exp = hex(f.next().unwrap());
        let seed: Vec<u8> = d.into_iter().chain(z).collect(); // ML-KEM-KeyGen draws d then z
        let (ek, dk) = ml_kem_768::KG::try_keygen_with_rng(&mut SeedRng::new(seed)).unwrap();
        assert_eq!(
            ek.into_bytes().as_ref(),
            ek_exp.as_slice(),
            "ek mismatch tc {tc}"
        );
        assert_eq!(
            dk.into_bytes().as_ref(),
            dk_exp.as_slice(),
            "dk mismatch tc {tc}"
        );
        checked += 1;
    }
    assert!(checked >= 3, "ran {checked} ML-KEM-768 known answer cases");
}

#[test]
fn ml_dsa_65_sign_and_verify_match_nist_acvp() {
    // Deterministic sigGen known answers. Our signer must reproduce the exact NIST signature from
    // the NIST secret key with a zero randomizer, and our verifier must accept the NIST signature
    // and reject a flipped byte, under the same context.
    let data = include_str!("vectors/mldsa65_siggen_acvp.txt");
    let mut checked = 0;
    for line in data
        .lines()
        .filter(|l| !l.starts_with('#') && !l.trim().is_empty())
    {
        let mut f = line.split_whitespace();
        let tc = f.next().unwrap();
        let deterministic = f.next().unwrap() == "1";
        let pk = hex(f.next().unwrap());
        let sk = hex(f.next().unwrap());
        let ctx = opt(f.next().unwrap());
        let msg = opt(f.next().unwrap());
        let sig_exp = hex(f.next().unwrap());

        let pk_arr = <[u8; ml_dsa_65::PK_LEN]>::try_from(pk.as_slice()).unwrap();
        let vk = ml_dsa_65::PublicKey::try_from_bytes(pk_arr).unwrap();
        let sig_arr = <[u8; ml_dsa_65::SIG_LEN]>::try_from(sig_exp.as_slice()).unwrap();
        assert!(vk.verify(&msg, &sig_arr, &ctx), "verify failed tc {tc}");

        let mut bad = sig_arr;
        bad[0] ^= 0x01;
        assert!(!vk.verify(&msg, &bad, &ctx), "tamper accepted tc {tc}");

        if deterministic {
            let sk_arr = <[u8; ml_dsa_65::SK_LEN]>::try_from(sk.as_slice()).unwrap();
            let signer = ml_dsa_65::PrivateKey::try_from_bytes(sk_arr).unwrap();
            // a zero randomizer is the deterministic variant NIST pins
            let sig = signer
                .try_sign_with_rng(&mut SeedRng::new(Vec::new()), &msg, &ctx)
                .unwrap();
            assert_eq!(sig.as_ref(), sig_exp.as_slice(), "sign mismatch tc {tc}");
        }
        checked += 1;
    }
    assert!(
        checked >= 3,
        "ran {checked} ML-DSA-65 sign known answer cases"
    );
}

#[test]
fn ml_kem_768_encap_decap_match_nist_acvp() {
    // encapDecap known answers. Decapsulating the NIST ciphertext with the NIST key yields the NIST
    // shared secret, and encapsulating with the NIST message reproduces the NIST ciphertext and
    // shared secret.
    let data = include_str!("vectors/mlkem768_encapdecap_acvp.txt");
    let mut checked = 0;
    for line in data
        .lines()
        .filter(|l| !l.starts_with('#') && !l.trim().is_empty())
    {
        let mut f = line.split_whitespace();
        let tc = f.next().unwrap();
        let ek = hex(f.next().unwrap());
        let dk = hex(f.next().unwrap());
        let c = hex(f.next().unwrap());
        let k = hex(f.next().unwrap());
        let m = hex(f.next().unwrap());

        let dk_arr = <[u8; ml_kem_768::DK_LEN]>::try_from(dk.as_slice()).unwrap();
        let dk_key = ml_kem_768::DecapsKey::try_from_bytes(dk_arr).unwrap();
        let c_arr = <[u8; ml_kem_768::CT_LEN]>::try_from(c.as_slice()).unwrap();
        let ct = ml_kem_768::CipherText::try_from_bytes(c_arr).unwrap();
        let ss = dk_key.try_decaps(&ct).unwrap();
        assert_eq!(
            ss.into_bytes().as_ref(),
            k.as_slice(),
            "decap mismatch tc {tc}"
        );

        let ek_arr = <[u8; ml_kem_768::EK_LEN]>::try_from(ek.as_slice()).unwrap();
        let ek_key = ml_kem_768::EncapsKey::try_from_bytes(ek_arr).unwrap();
        let (ss2, ct2) = ek_key.try_encaps_with_rng(&mut SeedRng::new(m)).unwrap();
        assert_eq!(
            ct2.into_bytes().as_ref(),
            c.as_slice(),
            "encap ct mismatch tc {tc}"
        );
        assert_eq!(
            ss2.into_bytes().as_ref(),
            k.as_slice(),
            "encap ss mismatch tc {tc}"
        );
        checked += 1;
    }
    assert!(checked >= 3, "ran {checked} ML-KEM-768 encapDecap cases");
}

#[test]
fn slh_dsa_128s_keygen_matches_nist_acvp() {
    use fips205::slh_dsa_sha2_128s as slh;
    use fips205::traits::SerDes as SlhSerDes;
    // SLH-DSA keyGen draws SK.seed then SK.prf then PK.seed from the generator, so feeding those
    // three NIST inputs in order reproduces the exact public and secret key NIST publishes.
    let data = include_str!("vectors/slhdsa_sha2_128s_keygen_acvp.txt");
    let mut checked = 0;
    for line in data
        .lines()
        .filter(|l| !l.starts_with('#') && !l.trim().is_empty())
    {
        let mut f = line.split_whitespace();
        let tc = f.next().unwrap();
        let sk_seed = hex(f.next().unwrap());
        let sk_prf = hex(f.next().unwrap());
        let pk_seed = hex(f.next().unwrap());
        let pk_exp = hex(f.next().unwrap());
        let sk_exp = hex(f.next().unwrap());
        let seed: Vec<u8> = sk_seed.into_iter().chain(sk_prf).chain(pk_seed).collect();
        let (pk, sk) = slh::try_keygen_with_rng(&mut SeedRng::new(seed)).unwrap();
        assert_eq!(
            pk.into_bytes().as_ref(),
            pk_exp.as_slice(),
            "pk mismatch tc {tc}"
        );
        assert_eq!(
            sk.into_bytes().as_ref(),
            sk_exp.as_slice(),
            "sk mismatch tc {tc}"
        );
        checked += 1;
    }
    assert!(
        checked >= 3,
        "ran {checked} SLH-DSA-SHA2-128s known answer cases"
    );
}
