// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
#pragma once

#include "TWBase.h"
#include "TWCoinType.h"
#include "TWData.h"
#include "TWStoredKey.h"
#include "TWStoredKeyResultData.h"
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
/// \return The JSON representation of a `SigningOutput` proto object.
extern TWString *_Nonnull TWAnySignerSignJSON(TWString *_Nonnull json, TWData *_Nonnull key, enum TWCoinType coin);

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

/// Signs a transaction specified by the signing input and coin type with the key of a StoredKey
/// account. The key is decrypted, used and wiped inside the library and never returned.
///
/// The account is the one of `key` for `coin` whose address is `address`; its key is derived from
/// the stored derivation path and must reproduce `address`. The signing input must not carry a
/// private key of its own. Supported for the coins whose signer takes a key this way: every EVM coin,
/// the Bitcoin family with a `Bitcoin.Proto.SigningInput` that has `signing_v2` set and names `coin`
/// in `coin_type`, Tron and Solana.
///
/// \param input The serialized data of a signing input that carries no private key.
/// \param coin The given coin type to sign the transaction for.
/// \param key Non-null pointer to a stored key.
/// \param address Non-null string, address of the stored account to sign with, exactly as stored.
/// \param password Non-null block of data, password of the stored key.
/// \note Returned object needs to be deleted with \TWStoredKeyResultDataDelete
/// \return Result whose error says why signing failed (see \TWStoredKeyError), and whose data is the
///         serialized `SigningOutput` on success, exactly as \TWAnySignerSign returns it: an error the
///         chain signer reports goes in its `error` field, so check it as for \TWAnySignerSign.
extern struct TWStoredKeyResultData* _Nonnull TWAnySignerSignWithStoredKey(TWData* _Nonnull input, enum TWCoinType coin, const struct TWStoredKey* _Nonnull key, TWString* _Nonnull address, TWData* _Nonnull password);

TW_EXTERN_C_END
