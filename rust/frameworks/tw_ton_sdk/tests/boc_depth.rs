// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

use tw_ton_sdk::boc::{BagOfCells, MAX_CELL_DEPTH};

/// Builds a BoC of `n` empty cells where the cell `i` references the cell `i + 1`.
fn chain_boc(n: usize) -> Vec<u8> {
    let mut boc = vec![0xb5, 0xee, 0x9c, 0x72, 0x02, 0x02];
    let be16 = |v: usize| (v as u16).to_be_bytes();
    boc.extend(be16(n)); // cells
    boc.extend(be16(1)); // roots
    boc.extend(be16(0)); // absent
    boc.extend(be16((n - 1) * 4 + 2)); // tot_cells_size
    boc.extend(be16(0)); // root index
    for i in 0..n - 1 {
        boc.extend([1, 0]); // 1 reference, empty data
        boc.extend(be16(i + 1));
    }
    boc.extend([0, 0]); // the last cell has no references
    boc
}

#[test]
fn test_boc_max_depth() {
    // A chain of `MAX_CELL_DEPTH + 1` cells has depth `MAX_CELL_DEPTH`.
    let boc = BagOfCells::parse(&chain_boc(MAX_CELL_DEPTH as usize + 1)).unwrap();
    assert_eq!(boc.single_root().unwrap().get_depth(0), MAX_CELL_DEPTH);

    BagOfCells::parse(&chain_boc(MAX_CELL_DEPTH as usize + 2)).unwrap_err();
}

/// A deep chain must be rejected, so that neither `Drop` nor `Debug` overflows a small stack.
/// WASM doesn't support spawning threads.
#[cfg(not(target_arch = "wasm32"))]
#[test]
fn test_boc_deep_chain_small_stack() {
    std::thread::Builder::new()
        .stack_size(512 * 1024)
        .spawn(|| BagOfCells::parse(&chain_boc(4095)).unwrap_err())
        .unwrap()
        .join()
        .unwrap();
}
