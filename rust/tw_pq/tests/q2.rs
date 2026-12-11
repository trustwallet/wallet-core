// SPDX-License-Identifier: Apache-2.0

use tw_pq::sizes::PQ_PUBLIC_KEY;
use tw_pq::HybridAccount;

// A spliced Q2 that pairs one account's secret with another's post quantum public key is rejected on
// import, rather than yielding an account whose own signatures never verify.
#[test]
fn inconsistent_q2_is_rejected() {
    let a = HybridAccount::from_seed(b"seed a for q2 consistency", 0).unwrap();
    let b = HybridAccount::from_seed(b"seed b for q2 consistency", 1).unwrap();
    let mut q2a = a.to_q2_secret();
    let q2b = b.to_q2_secret();
    let n = q2a.len();
    let m = q2b.len();
    q2a[n - PQ_PUBLIC_KEY..].copy_from_slice(&q2b[m - PQ_PUBLIC_KEY..]);
    assert!(HybridAccount::from_q2_secret(&q2a).is_err());
}

#[test]
fn consistent_q2_round_trips() {
    let a = HybridAccount::from_seed(b"seed for q2 round trip", 3).unwrap();
    let q2 = a.to_q2_secret();
    assert!(HybridAccount::from_q2_secret(&q2).is_ok());
}
