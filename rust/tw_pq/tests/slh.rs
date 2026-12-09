// SPDX-License-Identifier: Apache-2.0

use tw_pq::slh::{verify, SlhAccount, SlhPublicKey};

const SEED: &[u8] = b"wallet seed for the hash based account";
const ENTROPY: &[u8] = b"caller entropy for the hash based signer, well over the minimum length";

#[test]
fn slh_sign_verify_round_trip_and_tamper() {
    let a = SlhAccount::from_seed(SEED, 0).unwrap();
    let pk = a.public_key();
    let msg = b"authorize a transfer with the hash based signer";
    let sig = a.sign_with_entropy(ENTROPY, msg).unwrap();

    assert!(verify(&pk, msg, &sig).unwrap());
    assert!(!verify(&pk, b"a different message", &sig).unwrap());

    let pk2 = SlhPublicKey::from_bytes(&pk.to_bytes()).unwrap();
    assert!(verify(&pk2, msg, &sig).unwrap());
    assert!(pk.q1_address().starts_with("q1"));

    let mut bad = sig.clone();
    let n = bad.len();
    bad[n - 1] ^= 0x01;
    assert!(!verify(&pk, msg, &bad).unwrap());
}
