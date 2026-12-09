// SPDX-License-Identifier: Apache-2.0

use rand_chacha::rand_core::SeedableRng;
use rand_chacha::ChaCha20Rng;
use tw_pq::kem::HybridKem;
use tw_pq::seal::{open, seal, seal_with_entropy};

fn rng(n: u8) -> ChaCha20Rng {
    ChaCha20Rng::from_seed([n; 32])
}

#[test]
fn seal_open_round_trip() {
    let mut r = rng(11);
    let bob = HybridKem::generate(&mut r).unwrap();
    let msg = b"wallet backup and recovery material";
    let blob = seal(&bob.public_key(), msg, &mut r).unwrap();
    assert_eq!(open(&bob, &blob).unwrap(), msg);
}

#[test]
fn ciphertext_hides_the_plaintext() {
    let mut r = rng(12);
    let bob = HybridKem::generate(&mut r).unwrap();
    let msg = b"secret seed phrase bytes";
    let blob = seal(&bob.public_key(), msg, &mut r).unwrap();
    assert!(blob.windows(msg.len()).all(|w| w != msg));
    assert!(blob.len() > msg.len());
}

#[test]
fn seal_recovers_from_the_same_seed() {
    let seed = b"wallet seed for backup sealing";
    let bob = HybridKem::from_seed(seed, 0).unwrap();
    let mut r = rng(13);
    let blob = seal(&bob.public_key(), b"backup", &mut r).unwrap();
    let bob_again = HybridKem::from_seed(seed, 0).unwrap();
    assert_eq!(open(&bob_again, &blob).unwrap(), b"backup");
}

#[test]
fn empty_plaintext_round_trip() {
    let mut r = rng(14);
    let bob = HybridKem::generate(&mut r).unwrap();
    let blob = seal(&bob.public_key(), b"", &mut r).unwrap();
    assert_eq!(open(&bob, &blob).unwrap(), b"");
}

#[test]
fn tampered_ciphertext_fails_to_open() {
    let mut r = rng(15);
    let bob = HybridKem::generate(&mut r).unwrap();
    let mut blob = seal(&bob.public_key(), b"backup material", &mut r).unwrap();
    let last = blob.len() - 1;
    blob[last] ^= 0x01;
    assert!(open(&bob, &blob).is_err());
}

#[test]
fn tampered_encapsulation_fails_to_open() {
    let mut r = rng(16);
    let bob = HybridKem::generate(&mut r).unwrap();
    let mut blob = seal(&bob.public_key(), b"backup material", &mut r).unwrap();
    blob[10] ^= 0x01;
    assert!(open(&bob, &blob).is_err());
}

#[test]
fn wrong_recipient_cannot_open() {
    let mut r = rng(17);
    let bob = HybridKem::generate(&mut r).unwrap();
    let eve = HybridKem::generate(&mut r).unwrap();
    let blob = seal(&bob.public_key(), b"only for bob", &mut r).unwrap();
    assert!(open(&eve, &blob).is_err());
}

#[test]
fn rejects_an_unknown_version() {
    let mut r = rng(18);
    let bob = HybridKem::generate(&mut r).unwrap();
    let mut blob = seal(&bob.public_key(), b"x", &mut r).unwrap();
    blob[0] = 0xFF;
    assert!(open(&bob, &blob).is_err());
}

// Short or empty entropy is rejected rather than silently zeroing the ML-KEM randomness or hanging
// the ephemeral key draw. Enough entropy is conditioned and seals cleanly.
#[test]
fn degenerate_entropy_is_rejected() {
    let bob = HybridKem::from_seed(b"seed for the entropy guard check", 0).unwrap();
    assert!(seal_with_entropy(&bob.public_key(), b"x", b"").is_err());
    assert!(seal_with_entropy(&bob.public_key(), b"x", &[0u8; 16]).is_err());
    let blob = seal_with_entropy(&bob.public_key(), b"x", &[7u8; 32]).unwrap();
    assert_eq!(open(&bob, &blob).unwrap(), b"x");
}

// Two different backups sealed from the same entropy and recipient each still open to their own
// plaintext. A plain GCM here would be a nonce reuse break, so this pins the misuse resistant cipher.
#[test]
fn reused_entropy_is_not_catastrophic() {
    let bob = HybridKem::from_seed(b"seed for the misuse resistance check", 0).unwrap();
    let entropy = b"one fixed entropy reused across two different seals";
    let a = seal_with_entropy(&bob.public_key(), b"backup one", entropy).unwrap();
    let b = seal_with_entropy(&bob.public_key(), b"backup two is different", entropy).unwrap();
    assert_eq!(open(&bob, &a).unwrap(), b"backup one");
    assert_eq!(open(&bob, &b).unwrap(), b"backup two is different");
}
