// SPDX-License-Identifier: Apache-2.0

use tw_pq::account::QCoreAccount;

const SEED: &[u8] = b"wallet master seed for the qcore account";
const ENTROPY: &[u8] = b"caller entropy for signing and sealing, well over the minimum";

#[test]
fn account_recovers_from_the_same_seed() {
    let a = QCoreAccount::from_seed(SEED, 0).unwrap();
    let b = QCoreAccount::from_seed(SEED, 0).unwrap();
    assert_eq!(a.q1_address(), b.q1_address());
    assert_eq!(a.public_key().to_bytes(), b.public_key().to_bytes());
}

#[test]
fn account_signs_and_verifies() {
    let a = QCoreAccount::from_seed(SEED, 1).unwrap();
    let msg = b"authorize a transfer";
    let sig = a.sign_with_entropy(ENTROPY, msg).unwrap();
    assert!(a.verify(msg, &sig).unwrap());
    assert!(!a.verify(b"a different message", &sig).unwrap());
}

#[test]
fn account_seals_and_opens_any_asset_key() {
    let a = QCoreAccount::from_seed(SEED, 2).unwrap();
    // stands in for a stored chain private key, e.g. a bitcoin or ethereum secret
    let asset_key = [0x1fu8; 32];
    let sealed = a.seal_backup(&asset_key, ENTROPY).unwrap();
    assert_eq!(a.open_backup(&sealed).unwrap(), asset_key);

    // recovered from the same seed, a fresh instance opens the same backup
    let recovered = QCoreAccount::from_seed(SEED, 2).unwrap();
    assert_eq!(recovered.open_backup(&sealed).unwrap(), asset_key);
}

#[test]
fn a_different_account_cannot_open_the_backup() {
    let a = QCoreAccount::from_seed(SEED, 3).unwrap();
    let other = QCoreAccount::from_seed(SEED, 4).unwrap();
    let sealed = a.seal_backup(b"only for account three", ENTROPY).unwrap();
    assert!(other.open_backup(&sealed).is_err());
}
