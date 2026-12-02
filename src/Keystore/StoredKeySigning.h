// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#pragma once

#include "Data.h"
#include "PrivateKey.h"
#include "StoredKey.h"

#include <TrustWalletCore/TWCoinType.h>
#include <TrustWalletCore/TWData.h>
#include <TrustWalletCore/TWStoredKeyResultData.h>
#include <TrustWalletCore/TWString.h>

#include <functional>
#include <string>
#include <utility>

namespace TW::Keystore {

/// Outcome of an operation run with the key of a stored account: `error` (see TWStoredKeyError.h for
/// the cases and the order they are checked in) and, when it is `TWStoredKeyErrorOk`, the output in
/// `data`.
///
/// `message` is a fixed description of the failure, for diagnostics. It is a string literal by
/// construction, so it can never carry the input, an address, a password or key material.
struct StoredKeyResult {
    TWStoredKeyError error = TWStoredKeyErrorOk;
    Data data;
    const char* message = "";

    bool ok() const { return error == TWStoredKeyErrorOk; }

    static StoredKeyResult success(Data output) { return {TWStoredKeyErrorOk, std::move(output), ""}; }
    static StoredKeyResult failure(TWStoredKeyError error, const char* message) { return {error, {}, message}; }
};

/// An operation run with the decrypted key of a stored account, e.g. a chain signer. It must not keep
/// the key: the key is wiped as soon as the operation returns.
using KeyOperation = std::function<StoredKeyResult(const PrivateKey& privateKey)>;

/// Runs `operation` with the key of the account of `storedKey` identified by (`coin`, `address`),
/// decrypted with `password`, so the private key never leaves the library.
///
/// The account lookup runs before the (expensive, scrypt-based) decryption, so a call that cannot
/// succeed never runs the KDF. The account's stored derivation path is only trusted once the key
/// derived from it reproduces `address`, so a custom path signs with its own key and a tampered or
/// stale account record fails closed. Never mutates `storedKey` and never throws: an exception nothing
/// mapped to its own error is `TWStoredKeyErrorInternal`.
StoredKeyResult withStoredKey(const StoredKey& storedKey, TWCoinType coin, const std::string& address, const Data& password, const KeyOperation& operation);

/// `withStoredKey` for a C interface function: reads the C arguments and returns a new result, which
/// the caller deletes with `TWStoredKeyResultDataDelete`. Never returns null.
struct TWStoredKeyResultData* _Nonnull withStoredKey(const struct TWStoredKey* _Nonnull key, TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, const KeyOperation& operation);

/// A new C interface result holding `result`, for a function that fails before it needs the key.
struct TWStoredKeyResultData* _Nonnull newResult(StoredKeyResult result);

} // namespace TW::Keystore

/// Wrapper for C interface.
struct TWStoredKeyResultData {
    explicit TWStoredKeyResultData(TW::Keystore::StoredKeyResult result) : impl(std::move(result)) {}

    TW::Keystore::StoredKeyResult impl;
};
