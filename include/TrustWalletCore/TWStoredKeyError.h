// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#pragma once

#include "TWBase.h"

TW_EXTERN_C_BEGIN

/// Outcome of an operation that uses the key of a StoredKey account, such as the `*WithStoredKey`
/// signing functions (\TWAnySignerSignWithStoredKey, \TWEthereumMessageSignerSignMessageWithStoredKey
/// and the others).
///
/// Checks run in this order, and the first failure is returned: the coin and the input; the account
/// lookup (before the keystore is decrypted, so a call that cannot succeed never runs the KDF);
/// decryption (key format, password, payload); the derived address check; the operation itself.
TW_EXPORT_ENUM(uint32_t)
enum TWStoredKeyError {
    /// Succeeded; the result carries the output.
    TWStoredKeyErrorOk = 0,
    /// The operation is not supported for this coin.
    TWStoredKeyErrorUnsupportedCoin = 1,
    /// The input fails to parse or breaks the operation's input contract (e.g. it carries a private key).
    TWStoredKeyErrorInvalidInput = 2,
    /// A Solana message is exactly a transaction message, so signing it would sign a transaction.
    TWStoredKeyErrorTransactionBytesRefused = 3,
    /// The stored key has no account for the coin and address.
    TWStoredKeyErrorAccountNotFound = 4,
    /// The account record is ambiguous (one address under several paths), or the key derived from it
    /// does not produce the address.
    TWStoredKeyErrorAccountMismatch = 5,
    /// The keystore uses a KDF or cipher this library does not read.
    TWStoredKeyErrorUnsupportedKeyFormat = 6,
    /// The password fails the keystore MAC check.
    TWStoredKeyErrorWrongPassword = 7,
    /// The MAC check passes but the decrypted payload is not a valid mnemonic or private key.
    TWStoredKeyErrorDecryptionFailed = 8,
    /// The operation ran with the key but produced no output.
    TWStoredKeyErrorSigningFailed = 9,
    /// Unexpected failure inside the library.
    TWStoredKeyErrorInternal = 10,
};

TW_EXTERN_C_END
