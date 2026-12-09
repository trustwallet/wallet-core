// SPDX-License-Identifier: Apache-2.0

use k256::ecdsa::SigningKey;
use rand_chacha::rand_core::SeedableRng;
use rand_chacha::ChaCha20Rng;
use tw_pq::{sizes, verify, HybridAccount, HybridPublicKey};

fn rng() -> ChaCha20Rng {
    ChaCha20Rng::from_seed([7u8; 32])
}

#[test]
fn round_trip() {
    let mut r = rng();
    let acct = HybridAccount::generate(&mut r).unwrap();
    let pk = acct.public_key();
    let msg = b"send 1 unit to alice";
    let sig = acct.sign(&mut r, msg).unwrap();
    assert!(verify(&pk, msg, &sig).unwrap());
}

#[test]
fn opt_in_keeps_the_existing_secp256k1_key() {
    let mut r = rng();
    let existing = SigningKey::random(&mut r);
    let existing_pub = existing.verifying_key().to_sec1_bytes();
    let acct = HybridAccount::enable_on(&existing.to_bytes()).unwrap();
    assert_eq!(
        acct.public_key().to_bytes()[5..5 + sizes::CLASSICAL_PUBLIC_KEY],
        existing_pub[..]
    );
    let msg = b"hybrid over an existing wallet key";
    assert!(verify(&acct.public_key(), msg, &acct.sign(&mut r, msg).unwrap()).unwrap());
}

#[test]
fn opt_in_post_quantum_key_is_recoverable_from_the_same_secret() {
    // Enabling quantum security over the same classical secret must reproduce the same post quantum
    // key and the same Q1 address every time, so restoring the key from the mnemonic recovers the
    // whole account with nothing extra to back up.
    let mut r = rng();
    let secret = SigningKey::random(&mut r).to_bytes();
    let a = HybridAccount::enable_on(&secret).unwrap();
    let b = HybridAccount::enable_on(&secret).unwrap();
    assert_eq!(a.public_key().to_bytes(), b.public_key().to_bytes());
    assert_eq!(a.public_key().q1_address(), b.public_key().q1_address());

    // a different secret gives a different post quantum identity
    let other = SigningKey::random(&mut r).to_bytes();
    let c = HybridAccount::enable_on(&other).unwrap();
    assert_ne!(a.public_key().to_bytes(), c.public_key().to_bytes());
}

#[test]
fn short_master_seed_is_rejected() {
    assert!(HybridAccount::from_seed(b"", 0).is_err());
    assert!(HybridAccount::from_seed(b"too short", 0).is_err());
    // the shortest accepted seed is sixteen bytes
    assert!(HybridAccount::from_seed(&[0x5au8; 16], 0).is_ok());
}

#[test]
fn a_changed_message_is_rejected() {
    let mut r = rng();
    let acct = HybridAccount::generate(&mut r).unwrap();
    let sig = acct.sign(&mut r, b"pay alice").unwrap();
    assert!(!verify(&acct.public_key(), b"pay mallory", &sig).unwrap());
}

#[test]
fn a_tampered_classical_part_is_rejected() {
    let mut r = rng();
    let acct = HybridAccount::generate(&mut r).unwrap();
    let msg = b"authorize transfer";
    let mut sig = acct.sign(&mut r, msg).unwrap();
    sig[6] ^= 0x01;
    assert!(!verify(&acct.public_key(), msg, &sig).unwrap());
}

#[test]
fn a_tampered_post_quantum_part_is_rejected() {
    let mut r = rng();
    let acct = HybridAccount::generate(&mut r).unwrap();
    let msg = b"authorize transfer";
    let mut sig = acct.sign(&mut r, msg).unwrap();
    let last = sig.len() - 1;
    sig[last] ^= 0x01;
    assert!(!verify(&acct.public_key(), msg, &sig).unwrap());
}

#[test]
fn another_account_cannot_verify() {
    let mut r = rng();
    let a = HybridAccount::generate(&mut r).unwrap();
    let b = HybridAccount::generate(&mut r).unwrap();
    let msg = b"authorize transfer";
    let sig = a.sign(&mut r, msg).unwrap();
    assert!(!verify(&b.public_key(), msg, &sig).unwrap());
}

#[test]
fn public_key_survives_a_serialization_round_trip() {
    let mut r = rng();
    let acct = HybridAccount::generate(&mut r).unwrap();
    let bytes = acct.public_key().to_bytes();
    let restored = HybridPublicKey::from_bytes(&bytes).unwrap();
    let msg = b"restored key still verifies";
    assert!(verify(&restored, msg, &acct.sign(&mut r, msg).unwrap()).unwrap());
}

#[test]
fn sizes_match_fips_204() {
    assert_eq!(sizes::PQ_PUBLIC_KEY, 1952);
    assert_eq!(sizes::PQ_SIGNATURE, 3309);
    assert_eq!(sizes::CLASSICAL_PUBLIC_KEY, 33);
    assert_eq!(sizes::CLASSICAL_SIGNATURE, 64);
}
