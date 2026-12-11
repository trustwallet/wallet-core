// SPDX-License-Identifier: Apache-2.0

// Frozen output. Fixed seed, fixed entropy, pinned bytes. Any drift in the signer, the formats or the
// seal breaks these, so a change that would move what a wallet already signed cannot land unnoticed.

use sha3::{Digest, Sha3_256};
use tw_pq::kem::HybridKem;
use tw_pq::seal::{open, seal_with_entropy};
use tw_pq::{verify, HybridAccount};

const SEED: &[u8] = b"quantova qcore stability seed";
const ENTROPY: &[u8] = b"quantova qcore fixed entropy for the signature and the seal";
const MESSAGE: &[u8] = b"authorize a transfer of one unit";
const BACKUP: &[u8] = b"wallet backup and recovery material";

const Q1: &str = "q11d07gpy06a8hwym88yyzs0xt9tsfsquf7r59j8xk2llzaewhl5m3qsz9u5s";
const SIG_DIGEST: [u8; 32] = [
    31, 77, 177, 61, 7, 156, 146, 54, 113, 197, 191, 165, 104, 250, 140, 32, 228, 14, 145, 120, 6,
    39, 30, 90, 241, 166, 247, 210, 249, 162, 90, 199,
];
const SEAL_DIGEST: [u8; 32] = [
    105, 230, 95, 90, 108, 95, 232, 186, 78, 15, 39, 253, 156, 87, 63, 144, 77, 144, 219, 84, 233,
    125, 225, 59, 108, 68, 77, 238, 53, 101, 222, 171,
];

fn digest(b: &[u8]) -> [u8; 32] {
    Sha3_256::digest(b).into()
}

#[test]
fn signing_output_is_frozen() {
    let account = HybridAccount::from_seed(SEED, 0).unwrap();
    let pk = account.public_key();
    let sig = account.sign_with_entropy(ENTROPY, MESSAGE).unwrap();

    assert_eq!(pk.q1_address(), Q1);
    assert_eq!(digest(&sig), SIG_DIGEST);
    assert!(verify(&pk, MESSAGE, &sig).unwrap());

    let again = HybridAccount::from_seed(SEED, 0)
        .unwrap()
        .sign_with_entropy(ENTROPY, MESSAGE)
        .unwrap();
    assert_eq!(sig, again);
}

#[test]
fn seal_output_is_frozen() {
    let bob = HybridKem::from_seed(SEED, 0).unwrap();
    let blob = seal_with_entropy(&bob.public_key(), BACKUP, ENTROPY).unwrap();

    assert_eq!(digest(&blob), SEAL_DIGEST);
    assert_eq!(open(&bob, &blob).unwrap(), BACKUP);

    let again = seal_with_entropy(
        &HybridKem::from_seed(SEED, 0).unwrap().public_key(),
        BACKUP,
        ENTROPY,
    )
    .unwrap();
    assert_eq!(blob, again);
}
