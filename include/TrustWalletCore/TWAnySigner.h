// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
#pragma once

#include "TWBase.h"
#include "TWCoinType.h"
#include "TWData.h"
#include "TWPrivateKey.h"
#include "TWString.h"

TW_EXTERN_C_BEGIN

/// Represents a signer to sign transactions for any blockchain.
struct TWAnySigner;

/// Signs a transaction specified by the signing input and coin type.
///
/// \param input The serialized data of a signing input (e.g. TW.Bitcoin.Proto.SigningInput).
/// \param coin The given coin type to sign the transaction for.
/// \return The serialized data of a `SigningOutput` proto object. (e.g. TW.Bitcoin.Proto.SigningOutput).
extern TWData *_Nonnull TWAnySignerSign(TWData *_Nonnull input, enum TWCoinType coin);

/// Signs a transaction specified by the JSON representation of signing input, coin type and a private key, returning the JSON representation of the signing output.
///
/// \param json JSON representation of a signing input
/// \param key The private key to sign with.
/// \param coin The given coin type to sign the transaction for.
/// \return The JSON representation of a `SigningOutput` proto object, or null if the input cannot be signed.
extern TWString *_Nullable TWAnySignerSignJSON(TWString *_Nonnull json, TWData *_Nonnull key, enum TWCoinType coin);

/// Check if AnySigner supports signing JSON representation of signing input.
///
/// \param coin The given coin type to sign the transaction for.
/// \return true if AnySigner supports signing JSON representation of signing input for a given coin.
extern bool TWAnySignerSupportsJSON(enum TWCoinType coin);

/// Plans a transaction (for UTXO chains only).
///
/// \param input The serialized data of a signing input
/// \param coin The given coin type to plan the transaction for.
/// \return The serialized data of a `TransactionPlan` proto object.
extern TWData *_Nonnull TWAnySignerPlan(TWData *_Nonnull input, enum TWCoinType coin);

/// Signs a transaction specified by the signing input and coin type with `key`, so the caller never
/// copies the key bytes into the signing input (e.g. a key from \TWHDWalletGetKey or
/// \TWStoredKeyPrivateKey stays inside the library).
///
/// The signing input must not carry a private key of its own: `key` is the only key that signs.
/// Supported for every EVM coin, the Bitcoin family with a `Bitcoin.Proto.SigningInput` that has
/// `signing_v2` set and names `coin` in `coin_type`, Tron and Solana.
///
/// \param input The serialized data of a signing input that carries no private key.
/// \param coin The given coin type to sign the transaction for.
/// \param key Non-null pointer to the private key that signs the transaction.
/// \return The serialized data of a `SigningOutput` proto object, exactly as \TWAnySignerSign returns
///         it (an error the chain signer reports is in its `error` field), or null if the coin is not
///         supported, the input does not parse or the input carries a private key.
extern TWData *_Nullable TWAnySignerSignWithPrivateKey(TWData *_Nonnull input, enum TWCoinType coin, const struct TWPrivateKey *_Nonnull key);

TW_EXTERN_C_END
