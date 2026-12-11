// SPDX-License-Identifier: Apache-2.0

use rand_chacha::rand_core::SeedableRng;
use rand_chacha::ChaCha20Rng;
use tw_pq::{verify, HybridAccount};

fn seed() -> Vec<u8> {
    b"an example wallet master seed of sufficient length".to_vec()
}

#[test]
fn derivation_is_deterministic_and_recovers() {
    let a = HybridAccount::from_seed(&seed(), 0).unwrap();
    let b = HybridAccount::from_seed(&seed(), 0).unwrap();
    assert_eq!(a.public_key().to_bytes(), b.public_key().to_bytes());
    assert_eq!(a.public_key().q1_address(), b.public_key().q1_address());
    let mut r = ChaCha20Rng::from_seed([1u8; 32]);
    let sig = a.sign(&mut r, b"recovered account signs").unwrap();
    assert!(verify(&b.public_key(), b"recovered account signs", &sig).unwrap());
}

#[test]
fn different_account_index_differs() {
    let a = HybridAccount::from_seed(&seed(), 0).unwrap();
    let c = HybridAccount::from_seed(&seed(), 1).unwrap();
    assert_ne!(a.public_key().to_bytes(), c.public_key().to_bytes());
}

#[test]
fn q1_address_is_quantova_bech32m() {
    let a = HybridAccount::from_seed(&seed(), 0).unwrap();
    let addr = a.public_key().q1_address();
    assert!(addr.starts_with("q1"), "expected a q1 address, got {addr}");
}

#[test]
fn q2_secret_round_trips() {
    let a = HybridAccount::from_seed(&seed(), 0).unwrap();
    let blob = a.to_q2_secret();
    let b = HybridAccount::from_q2_secret(&blob).unwrap();
    assert_eq!(a.public_key().to_bytes(), b.public_key().to_bytes());
    let mut r = ChaCha20Rng::from_seed([2u8; 32]);
    let sig = b.sign(&mut r, b"q2 restored signs").unwrap();
    assert!(verify(&a.public_key(), b"q2 restored signs", &sig).unwrap());
}
