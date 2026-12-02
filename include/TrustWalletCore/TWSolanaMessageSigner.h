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

/// Solana raw message signing with the key of a StoredKey account.
TW_EXPORT_STRUCT
struct TWSolanaMessageSigner;

/// Signs the raw message bytes (ed25519, no off-chain message header) with the key of a StoredKey
/// account, as a dApp message is signed with the private key directly. The key is decrypted, used and
/// wiped inside the library and never returned. The account is the one of `key` for `coin` (Solana)
/// whose address is `address`; its key must reproduce `address`.
///
/// Bytes that are exactly a Solana transaction message (a complete legacy or v0 message that passes
/// the validator's header and index rules and uses every byte) are refused with
/// \TWStoredKeyErrorInvalidInput before the key is decrypted, so this function never produces a
/// transaction signature. No other message is invalid input.
///
/// \param key Non-null pointer to a stored key
/// \param coin Coin type of the signing account; only Solana is supported
/// \param address Non-null string, address of the stored account to sign with, exactly as stored
/// \param password Non-null block of data, password of the stored key
/// \param message Non-null block of data, the raw message bytes
/// \note Returned object needs to be deleted with \TWStoredKeyResultDataDelete
/// \return Result whose error says why signing failed (see \TWStoredKeyError), and whose data is the
///         64-byte ed25519 signature on success
TW_EXPORT_STATIC_METHOD
struct TWStoredKeyResultData* _Nonnull TWSolanaMessageSignerSignMessageWithStoredKey(const struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull message);

TW_EXTERN_C_END
