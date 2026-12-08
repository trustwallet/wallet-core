// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

use tw_encoding::base58;
use tw_memory::test_utils::tw_data_helper::TWDataHelper;
use tw_solana::modules::tx_signer::TxSigner;
use tw_solana::transaction::versioned::VersionedTransaction;
use tw_solana::SOLANA_ALPHABET;
use wallet_core_rs::ffi::solana::transaction::tw_solana_transaction_is_transaction_message;

fn is_transaction_message(message: &[u8]) -> bool {
    let message = TWDataHelper::create(message.to_vec());
    unsafe { tw_solana_transaction_is_transaction_message(message.ptr()) }
}

/// A legacy message: 3 static keys, one instruction (System transfer).
fn legacy_transfer_message(num_required_signatures: u8, program_index: u8) -> Vec<u8> {
    let mut m = vec![num_required_signatures, 0, 1, 3];
    for fill in [1, 2, 0, 3] {
        m.extend([fill; 32]);
    }
    m.extend([1, program_index, 2, 0, 1, 12]);
    m.extend([2, 0, 0, 0, 0xe8, 3, 0, 0, 0, 0, 0, 0]);
    m
}

/// A v0 message: 2 static keys, one instruction, one lookup table adding one writable key.
fn v0_message_with_lookup(account_index: u8, program_index: u8) -> Vec<u8> {
    let mut m = vec![0x80, 1, 0, 1, 2];
    for fill in [1, 0, 3] {
        m.extend([fill; 32]);
    }
    m.extend([1, program_index, 2, 0, account_index, 0]);
    m.push(1);
    m.extend([9; 32]);
    m.extend([1, 0, 0]);
    m
}

fn decode_base58(s: &str) -> Vec<u8> {
    base58::decode(s, SOLANA_ALPHABET).unwrap()
}

/// Parity with the app rule (SC-140951): the vectors of mobile-monorepo
/// `solana-transaction-message.parity.test.ts` (Kotlin `TestSolanaTransactionMessage`).
#[test]
fn test_solana_is_transaction_message_app_parity() {
    let dapp_message = decode_base58("hRVNTcYhAHz6jnDZ77Vyz998wVUKdtREqYLt5dMDk1Qg7JNgVC3Tf8ZH1AsRbdQSufdXvCjbYRoBjGwNQNMwXZYkBFgRcfYFxyTvTxkhSEw537AUkEHC7Qc5rrQK1b65QEnpn5z4vqeuhzBWiJ4c8J3x6HRyS5WLA8CyeTegbs7hGpBJkgNxahKTYVXKeZBA1F6NoZ31cGyJih68Myf4qZVo5x7JL8Vzic6JZXwP6855tRRKb7ctWdqT7MNCJcJEFiapnpfYZZEfUqok9hGr7dgFkohoE8MdS6zHhBc9qqAPCmHwzbkL6NC9o61hVd5joUvKtAw43c93RByzueSoUv8BeLMBLgdKgufh3j2EFVjh5QTNmXzLSPBLj2qdDTyoqgPujc4rneUBHdTZPCcb5AzzWssvs6hoJ5U9ewjjR216ZB7DQnU2f4xPuHrUqUzh4MU2Geqj7YZKVeRDWmLhihEpeV5ie4UBZxCkZfAvYv4rhskMdmG24zyB29DWAarkbztWNS6JF88Piit7dHb4KBNzP4ZtyoBoTk9Nqt9LQBAS7B498wy7mFnepsvXrc919HvSMj4XNnf3DPvKNN1UUKejv9p2wudmn9UL1sHQTnvJKsduRBVhjGAUCZKx6B41mJHr44iBDy7cjYPu2jmeq7gDMsC4kDeLDFbPLFgVEQr4kT6JeYDUZmyvLj5KNS85BHi8czckhJMf1Z8gr5pJgMGgdiBxEubau6NU1jEwC4zb9dbNCR9kLAibPj9HPcRW46jANvsEojawJ2MCU2HLyaHS");
    assert!(is_transaction_message(&dapp_message));
    assert!(is_transaction_message(&legacy_transfer_message(1, 2)));
    assert!(is_transaction_message(&v0_message_with_lookup(2, 1)));

    // Account index past the lookup keys.
    assert!(!is_transaction_message(&v0_message_with_lookup(3, 1)));
    // Program loaded from a lookup table.
    assert!(!is_transaction_message(&v0_message_with_lookup(2, 2)));
    // Unsupported version.
    let mut v1 = v0_message_with_lookup(2, 1);
    v1[0] = 0x81;
    assert!(!is_transaction_message(&v1));
    assert!(!is_transaction_message(b"Sign in to example.com"));
    assert!(!is_transaction_message(&[]));
    assert!(!is_transaction_message(&[7; 32]));
    // WalletConnect `solana_signMessage`.
    let wc_message = decode_base58(
        "X3CUgCGzyn43DTAbUKnTMDzcGWMooJT2hPSZinjfN1QUgVNYYfeoJ5zg6i4MY6ZgL16UZzMCKew",
    );
    assert!(!is_transaction_message(&wc_message));
    // Off-chain message.
    let mut offchain = b"\xffsolana offchain".to_vec();
    offchain.extend(legacy_transfer_message(1, 2));
    assert!(!is_transaction_message(&offchain));
    // Missing byte.
    let legacy = legacy_transfer_message(1, 2);
    assert!(!is_transaction_message(&legacy[..legacy.len() - 1]));
    // No writable signer.
    assert!(!is_transaction_message(&legacy_transfer_message(0, 2)));
    // Program index past the static keys.
    assert!(!is_transaction_message(&legacy_transfer_message(1, 3)));
}

/// The message of a wallet-core transaction is refused; padding it by a byte, which a validator
/// would not accept, makes it an ordinary message.
#[test]
fn test_solana_is_transaction_message_signed_transaction() {
    // https://explorer.solana.com/tx/3KbvREZUat76wgWMtnJfWbJL74Vzh4U2eabVJa3Z3bb2fPtW8AREP5pbmRwUrxZCESbTomWpL41PeKDcPGbojsej?cluster=devnet
    let encoded_tx = "AnQTYwZpkm3fs4SdLxnV6gQj3hSLsyacpxDdLMALYWObm722f79IfYFTbZeFK9xHtMumiDOWAM2hHQP4r/GtbARpncaXgOVFv7OgbRLMbuCEJHO1qwcdCbtH72VzyzU8yw9sqqHIAaCUE8xaQTgT6Z5IyZfeyMe2QGJIfOjz65UPAgACBssq8Im1alV3N7wXGODL8jLPWwLhTuCqfGZ1Iz9fb5tXlMOJD6jUvASrKmdtLK/qXNyJns2Vqcvlk+nfJYdZaFpIWiT/tAcEYbttfxyLdYxrLckAKdVRtf1OrNgtZeMCII4SAn6SYaaidrX/AN3s/aVn/zrlEKW0cEUIatHVDKtXO0Qss5EhV/E6kz0BNCgtAytf/s0Botvxt3kGCN8ALqcG3fbh12Whk9nL4UbO63msHLSF7V9bN5E6jPWFfv8Aqe6sdLXiXSDILEtzckCjkjchiSf6zVGpMYiAE5BE2IqHAQUEAgQDAQoMoA8AAAAAAAAG";
    let tx = VersionedTransaction::from_base64(encoded_tx).unwrap();
    let mut message = TxSigner::preimage_versioned(&tx.message).unwrap();
    assert!(is_transaction_message(&message));

    message.push(0);
    assert!(!is_transaction_message(&message));
}

/// A length in a non-canonical (alias) `short_vec` encoding is rejected by the validator's
/// decoder, so such bytes are not a transaction message.
#[test]
fn test_solana_is_transaction_message_alias_length() {
    let mut legacy = legacy_transfer_message(1, 2);
    // The number of static keys, 3, encoded in two bytes.
    legacy.splice(3..4, [0x83, 0x00]);
    assert!(!is_transaction_message(&legacy));
}

#[test]
fn test_solana_is_transaction_message_null_fails_closed() {
    assert!(unsafe { tw_solana_transaction_is_transaction_message(std::ptr::null_mut()) });
}
