// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#pragma once

#include "TWBase.h"
#include "TWCoinType.h"
#include "TWData.h"
#include "TWString.h"
#include "TWPrivateKey.h"
#include "TWPublicKey.h"
#include "TWStoredKey.h"
#include "TWStoredKeyResultData.h"

TW_EXTERN_C_BEGIN

/// Tron message signing and verification.
///
/// Tron and some other wallets support a message signing & verification format, to create a proof (a signature)
/// that someone has access to the private keys of a specific address.
TW_EXPORT_STRUCT
struct TWTronMessageSigner;

/// Sign a message.
///
/// \param privateKey: the private key used for signing
/// \param message: A custom message which is input to the signing.
/// \returns the signature, Hex-encoded. On invalid input empty string is returned. Returned object needs to be deleted after use.
TW_EXPORT_STATIC_METHOD
TWString* _Nonnull TWTronMessageSignerSignMessage(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull message);

/// Verify signature for a message.
///
/// \param pubKey: pubKey that will verify and recover the message from the signature
/// \param message: the message signed (without prefix)
/// \param signature: in Hex-encoded form.
/// \returns false on any invalid input (does not throw), true if the message can be recovered from the signature
TW_EXPORT_STATIC_METHOD
bool TWTronMessageSignerVerifyMessage(const struct TWPublicKey* _Nonnull pubKey, TWString* _Nonnull message, TWString* _Nonnull signature);

/// Signs a message (TronWeb signMessageV2) with the key of a StoredKey account, as
/// \TWTronMessageSignerSignMessage does for the same bytes. The key is decrypted, used and wiped
/// inside the library and never returned. The account is the one of `key` for `coin` (Tron) whose
/// address is `address`; its key must reproduce `address`.
///
/// \param key Non-null pointer to a stored key
/// \param coin Coin type of the signing account; only Tron is supported
/// \param address Non-null string, address of the stored account to sign with, exactly as stored
/// \param password Non-null block of data, password of the stored key
/// \param message Non-null block of data, the message bytes
/// \note Returned object needs to be deleted with \TWStoredKeyResultDataDelete
/// \return Result whose error says why signing failed (see \TWStoredKeyError), and whose data is the
///         65-byte signature r || s || v (v = 27/28) on success
TW_EXPORT_STATIC_METHOD
struct TWStoredKeyResultData* _Nonnull TWTronMessageSignerSignMessageWithStoredKey(const struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull message);

TW_EXTERN_C_END
