// SPDX-License-Identifier: Apache-2.0

//! Timing for the QCore suite. Release build, single core, deterministic generator.
use rand_chacha::rand_core::SeedableRng;
use rand_chacha::ChaCha20Rng;
use std::time::Instant;
use tw_pq::kem::HybridKem;
use tw_pq::seal::{open, seal};
use tw_pq::slh::{verify as slh_verify, SlhAccount};
use tw_pq::{verify, HybridAccount};

fn time<F: FnMut()>(n: u32, mut f: F) -> f64 {
    let t = Instant::now();
    for _ in 0..n {
        f();
    }
    t.elapsed().as_secs_f64() * 1e3 / n as f64
}

fn main() {
    let mut r = ChaCha20Rng::from_seed([9u8; 32]);
    let seed = b"a wallet master seed for the benchmark run";

    let acct = HybridAccount::generate(&mut r).unwrap();
    let pk = acct.public_key();
    let msg = b"authorize a transfer of one unit";
    let sig = acct.sign(&mut r, msg).unwrap();
    let bob = HybridKem::generate(&mut r).unwrap();
    let (env, _) = bob.public_key().encapsulate(&mut r).unwrap();
    let backup = [0x5au8; 128];
    let sealed = seal(&bob.public_key(), &backup, &mut r).unwrap();
    let slh_entropy = [0x3cu8; 48];
    let slh = SlhAccount::from_seed(seed, 0).unwrap();
    let slh_pk = slh.public_key();
    let slh_sig = slh.sign_with_entropy(&slh_entropy, msg).unwrap();

    let n = 200u32;
    let mut idx = 0u32;
    println!("operation            ms/op");
    println!(
        "sign keygen          {:.3}",
        time(n, || {
            HybridAccount::generate(&mut r).unwrap();
        })
    );
    println!(
        "derive from seed     {:.3}",
        time(n, || {
            idx += 1;
            HybridAccount::from_seed(seed, idx).unwrap();
        })
    );
    println!(
        "sign                 {:.3}",
        time(n, || {
            acct.sign(&mut r, msg).unwrap();
        })
    );
    println!(
        "verify               {:.3}",
        time(n * 5, || {
            verify(&pk, msg, &sig).unwrap();
        })
    );
    println!(
        "kem keygen           {:.3}",
        time(n, || {
            HybridKem::generate(&mut r).unwrap();
        })
    );
    println!(
        "kem encapsulate      {:.3}",
        time(n, || {
            bob.public_key().encapsulate(&mut r).unwrap();
        })
    );
    println!(
        "kem decapsulate      {:.3}",
        time(n, || {
            bob.decapsulate(&env).unwrap();
        })
    );
    println!(
        "seal 128 bytes       {:.3}",
        time(n, || {
            seal(&bob.public_key(), &backup, &mut r).unwrap();
        })
    );
    println!(
        "open 128 bytes       {:.3}",
        time(n, || {
            open(&bob, &sealed).unwrap();
        })
    );
    println!(
        "slh keygen           {:.3}",
        time(5, || {
            SlhAccount::from_seed(seed, 7).unwrap();
        })
    );
    println!(
        "slh sign             {:.3}",
        time(5, || {
            slh.sign_with_entropy(&slh_entropy, msg).unwrap();
        })
    );
    println!(
        "slh verify           {:.3}",
        time(n, || {
            slh_verify(&slh_pk, msg, &slh_sig).unwrap();
        })
    );
    println!();
    println!(
        "sign signature {} bytes  sign public key {} bytes",
        sig.len(),
        pk.to_bytes().len()
    );
    println!(
        "kem ciphertext {} bytes  kem public key {} bytes",
        env.len(),
        bob.public_key().to_bytes().len()
    );
    println!(
        "sealed blob {} bytes for a {} byte backup",
        sealed.len(),
        backup.len()
    );
    println!(
        "slh signature {} bytes  slh public key {} bytes",
        slh_sig.len(),
        slh_pk.to_bytes().len()
    );
    println!("q1 address {}", pk.q1_address());
}
