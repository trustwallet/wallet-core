// SPDX-License-Identifier: Apache-2.0

// Adversarial cover for the account and the hash based signer, the two surfaces added after the first
// security pass. Tamper, wrong recipient, short entropy, cross scheme and a byte fuzz that must not panic.

use tw_pq::account::QCoreAccount;
use tw_pq::slh::{
    verify as slh_verify, verify_with_context as slh_verify_ctx, SlhAccount, SlhPublicKey,
};

const SEED: &[u8] = b"hardening seed for the account and slh checks";
const ENTROPY: &[u8] = b"caller entropy well over the thirty two byte minimum for these tests";

#[test]
fn account_backup_tamper_and_short_entropy_fail_closed() {
    let a = QCoreAccount::from_seed(SEED, 0).unwrap();
    let mut sealed = a
        .seal_backup(b"a stored asset private key", ENTROPY)
        .unwrap();
    let n = sealed.len();
    sealed[n - 1] ^= 0x01;
    assert!(a.open_backup(&sealed).is_err());
    assert!(a.seal_backup(b"x", b"too short").is_err());

    let other = QCoreAccount::from_seed(SEED, 9).unwrap();
    let good = a.seal_backup(b"only for account zero", ENTROPY).unwrap();
    assert!(other.open_backup(&good).is_err());
}

#[test]
fn signature_is_bound_to_its_context() {
    let a = QCoreAccount::from_seed(SEED, 7).unwrap();
    let msg = b"authorize a transfer";
    let sig = a
        .sign_with_entropy_context(ENTROPY, msg, b"chain-a")
        .unwrap();
    assert!(a.verify_with_context(msg, &sig, b"chain-a").unwrap());
    assert!(!a.verify_with_context(msg, &sig, b"chain-b").unwrap());
    assert!(!a.verify(msg, &sig).unwrap());
}

#[test]
fn oversized_context_fails_closed_never_panics() {
    // FIPS 204 and FIPS 205 cap the context string at 255 bytes. A context at the limit must sign
    // and verify, and one over it must return an error, never panic, on both signers.
    let a = QCoreAccount::from_seed(SEED, 3).unwrap();
    let msg = b"authorize a transfer";

    let at_limit = vec![0x11u8; 255];
    let sig = a
        .sign_with_entropy_context(ENTROPY, msg, &at_limit)
        .unwrap();
    assert!(a.verify_with_context(msg, &sig, &at_limit).unwrap());

    let over_limit = vec![0x11u8; 256];
    assert!(a
        .sign_with_entropy_context(ENTROPY, msg, &over_limit)
        .is_err());
    // a verify call carrying an oversized context returns a clean false, not a panic
    assert!(!a.verify_with_context(msg, &sig, &over_limit).unwrap());

    let s = SlhAccount::from_seed(SEED, 3).unwrap();
    let spk = s.public_key();
    let ssig = s
        .sign_with_entropy_context(ENTROPY, msg, &at_limit)
        .unwrap();
    assert!(slh_verify_ctx(&spk, msg, &ssig, &at_limit).unwrap());
    assert!(s
        .sign_with_entropy_context(ENTROPY, msg, &over_limit)
        .is_err());
    assert!(!slh_verify_ctx(&spk, msg, &ssig, &over_limit).unwrap());
}

#[test]
fn slh_tamper_reproducible_and_no_panic() {
    let a = SlhAccount::from_seed(SEED, 0).unwrap();
    let pk = a.public_key();
    let msg = b"authorize with the hash based signer";
    let sig = a.sign_with_entropy(ENTROPY, msg).unwrap();
    assert!(slh_verify(&pk, msg, &sig).unwrap());

    // tamper the classical region
    let mut c = sig.clone();
    c[6] ^= 0x01;
    assert!(!slh_verify(&pk, msg, &c).unwrap());

    // tamper the hash based tail
    let mut p = sig.clone();
    let n = p.len();
    p[n - 2] ^= 0x01;
    assert!(!slh_verify(&pk, msg, &p).unwrap());

    // short entropy is rejected
    assert!(a.sign_with_entropy(b"short", msg).is_err());

    // deterministic under the same seed and entropy
    let again = SlhAccount::from_seed(SEED, 0)
        .unwrap()
        .sign_with_entropy(ENTROPY, msg)
        .unwrap();
    assert_eq!(sig, again);

    // fuzz the parsers over odd lengths, nothing may panic
    for len in 0..96usize {
        let junk = vec![0xA5u8; len];
        let _ = SlhPublicKey::from_bytes(&junk);
        let _ = slh_verify(&pk, msg, &junk);
    }
}
