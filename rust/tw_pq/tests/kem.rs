// SPDX-License-Identifier: Apache-2.0

use rand_chacha::rand_core::SeedableRng;
use rand_chacha::ChaCha20Rng;
use tw_pq::kem::{HybridKem, HybridKemPublicKey};

fn rng(n: u8) -> ChaCha20Rng {
    ChaCha20Rng::from_seed([n; 32])
}

#[test]
fn kem_round_trip() {
    let mut r = rng(3);
    let bob = HybridKem::generate(&mut r).unwrap();
    let (env, ss_send) = bob.public_key().encapsulate(&mut r).unwrap();
    assert_eq!(ss_send, bob.decapsulate(&env).unwrap());
}

#[test]
fn kem_public_key_serialization_round_trip() {
    let mut r = rng(4);
    let bob = HybridKem::generate(&mut r).unwrap();
    let pk = HybridKemPublicKey::from_bytes(&bob.public_key().to_bytes()).unwrap();
    let (env, ss_send) = pk.encapsulate(&mut r).unwrap();
    assert_eq!(ss_send, bob.decapsulate(&env).unwrap());
}

#[test]
fn kem_derivation_recovers() {
    let seed = b"wallet seed for kem recovery";
    let a = HybridKem::from_seed(seed, 0).unwrap();
    let b = HybridKem::from_seed(seed, 0).unwrap();
    assert_eq!(a.public_key().to_bytes(), b.public_key().to_bytes());
    let mut r = rng(5);
    let (env, ss) = a.public_key().encapsulate(&mut r).unwrap();
    assert_eq!(ss, b.decapsulate(&env).unwrap());
}

#[test]
fn tampered_ciphertext_does_not_recover_the_secret() {
    let mut r = rng(6);
    let bob = HybridKem::generate(&mut r).unwrap();
    let (mut env, ss_send) = bob.public_key().encapsulate(&mut r).unwrap();
    let last = env.len() - 1;
    env[last] ^= 0x01;
    assert_ne!(ss_send, bob.decapsulate(&env).unwrap());
}

#[test]
fn tampered_classical_part_does_not_recover_the_secret() {
    let mut r = rng(7);
    let bob = HybridKem::generate(&mut r).unwrap();
    let (mut env, ss_send) = bob.public_key().encapsulate(&mut r).unwrap();
    env[5] ^= 0x01;
    if let Ok(ss) = bob.decapsulate(&env) {
        assert_ne!(ss, ss_send);
    }
}
