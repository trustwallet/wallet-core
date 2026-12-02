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

/// Ethereum message signing and verification.
///
/// Ethereum and some other wallets support a message signing & verification format, to create a proof (a signature)
/// that someone has access to the private keys of a specific address.
TW_EXPORT_STRUCT
struct TWEthereumMessageSigner;

/// Sign a typed message EIP-712 V4.
///
/// \param privateKey: the private key used for signing
/// \param messageJson: A custom typed data message in json
/// \returns the signature, Hex-encoded. On invalid input empty string is returned. Returned object needs to be deleted after use.
TW_EXPORT_STATIC_METHOD
TWString* _Nonnull TWEthereumMessageSignerSignTypedMessage(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull messageJson);

/// Sign a typed message EIP-712 V4 with EIP-155 replay attack protection.
///
/// \param privateKey: the private key used for signing
/// \param messageJson: A custom typed data message in json
/// \param chainId: chainId for eip-155 protection
/// \returns the signature, Hex-encoded. On invalid input empty string is returned or invalid chainId error message. Returned object needs to be deleted after use.
TW_EXPORT_STATIC_METHOD
TWString* _Nonnull TWEthereumMessageSignerSignTypedMessageEip155(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull messageJson, int chainId);

/// Sign a message.
///
/// \param privateKey: the private key used for signing
/// \param message: A custom message which is input to the signing.
/// \returns the signature, Hex-encoded. On invalid input empty string is returned. Returned object needs to be deleted after use.
TW_EXPORT_STATIC_METHOD
TWString* _Nonnull TWEthereumMessageSignerSignMessage(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull message);

/// Sign a message with Immutable X msg type.
///
/// \param privateKey: the private key used for signing
/// \param message: A custom message which is input to the signing.
/// \returns the signature, Hex-encoded. On invalid input empty string is returned. Returned object needs to be deleted after use.
TW_EXPORT_STATIC_METHOD
TWString* _Nonnull TWEthereumMessageSignerSignMessageImmutableX(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull message);

/// Sign a message with Eip-155 msg type.
///
/// \param privateKey: the private key used for signing
/// \param message: A custom message which is input to the signing.
/// \param chainId: chainId for eip-155 protection
/// \returns the signature, Hex-encoded. On invalid input empty string is returned. Returned object needs to be deleted after use.
TW_EXPORT_STATIC_METHOD
TWString* _Nonnull TWEthereumMessageSignerSignMessageEip155(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull message, int chainId);

/// Verify signature for a message.
///
/// \param pubKey: pubKey that will verify and recover the message from the signature
/// \param message: the message signed (without prefix)
/// \param signature: in Hex-encoded form.
/// \returns false on any invalid input (does not throw), true if the message can be recovered from the signature
TW_EXPORT_STATIC_METHOD
bool TWEthereumMessageSignerVerifyMessage(const struct TWPublicKey* _Nonnull pubKey, TWString* _Nonnull message, TWString* _Nonnull signature);

/// Signs a message (EIP-191 personal_sign, legacy `v` = 27/28) with the key of a StoredKey account,
/// as \TWEthereumMessageSignerSignMessage does for a hex-encoded message. The key is decrypted, used
/// and wiped inside the library and never returned. The account is the one of `key` for `coin` whose
/// address is `address`; its key must reproduce `address`.
///
/// \param key Non-null pointer to a stored key
/// \param coin EVM coin type of the signing account
/// \param address Non-null string, address of the stored account to sign with, exactly as stored
/// \param password Non-null block of data, password of the stored key
/// \param message Non-null block of data, the raw message bytes
/// \note Returned object needs to be deleted with \TWStoredKeyResultDataDelete
/// \return Result whose error says why signing failed (see \TWStoredKeyError), and whose data is the
///         65-byte signature r || s || v on success
TW_EXPORT_STATIC_METHOD
struct TWStoredKeyResultData* _Nonnull TWEthereumMessageSignerSignMessageWithStoredKey(const struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull message);

/// Signs typed data (EIP-712, legacy `v` = 27/28) with the key of a StoredKey account, as
/// \TWEthereumMessageSignerSignTypedMessage does. Account selection as in
/// \TWEthereumMessageSignerSignMessageWithStoredKey.
///
/// \param key Non-null pointer to a stored key
/// \param coin EVM coin type of the signing account
/// \param address Non-null string, address of the stored account to sign with, exactly as stored
/// \param password Non-null block of data, password of the stored key
/// \param messageJson Non-null string, EIP-712 typed data JSON
/// \note Returned object needs to be deleted with \TWStoredKeyResultDataDelete
/// \return Result whose error says why signing failed (see \TWStoredKeyError), and whose data is the
///         65-byte signature r || s || v on success
TW_EXPORT_STATIC_METHOD
struct TWStoredKeyResultData* _Nonnull TWEthereumMessageSignerSignTypedMessageWithStoredKey(const struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWString* _Nonnull messageJson);

/// Biz smart-account signature with the key of a StoredKey account: signs the hash of
/// \TWBizGetEncodedHash computed with `sender` = `address`, as \TWBizGetSignedHash does, so the
/// signature can only authorize operations of the signing account itself. Account selection as in
/// \TWEthereumMessageSignerSignMessageWithStoredKey.
///
/// \param key Non-null pointer to a stored key
/// \param coin EVM coin type of the signing account
/// \param address Non-null string, address of the stored account to sign with, exactly as stored
/// \param password Non-null block of data, password of the stored key
/// \param chainId Non-null block of data, chain id (big endian)
/// \param codeAddress Non-null string, Biz contract address
/// \param codeName Non-null string, Biz contract name
/// \param codeVersion Non-null string, Biz contract version
/// \param typeHash Non-null string, type hash
/// \param domainSeparatorHash Non-null string, domain separator hash
/// \param userOpHash Non-null string, hash to wrap (UserOperation hash or EIP-712 hash)
/// \note Returned object needs to be deleted with \TWStoredKeyResultDataDelete
/// \return Result whose error says why signing failed (see \TWStoredKeyError), and whose data is the
///         65-byte signature r || s || v (v = 27/28) on success
TW_EXPORT_STATIC_METHOD
struct TWStoredKeyResultData* _Nonnull TWEthereumMessageSignerSignBizUserOpHashWithStoredKey(const struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull chainId, TWString* _Nonnull codeAddress, TWString* _Nonnull codeName, TWString* _Nonnull codeVersion, TWString* _Nonnull typeHash, TWString* _Nonnull domainSeparatorHash, TWString* _Nonnull userOpHash);

/// EIP-7702 authorization with the key of a StoredKey account: delegates the account to
/// `contractAddress`, as \TWEip7702SignAuthorization does. Account selection as in
/// \TWEthereumMessageSignerSignMessageWithStoredKey.
///
/// \param key Non-null pointer to a stored key
/// \param coin EVM coin type of the signing account
/// \param address Non-null string, address of the stored account to sign with, exactly as stored
/// \param password Non-null block of data, password of the stored key
/// \param chainId Non-null block of data, chain id (big endian)
/// \param contractAddress Non-null string, address of the contract the account delegates to
/// \param nonce Non-null block of data, account nonce (big endian)
/// \note Returned object needs to be deleted with \TWStoredKeyResultDataDelete
/// \return Result whose error says why signing failed (see \TWStoredKeyError), and whose data is the
///         signed authorization JSON (as \TWEip7702SignAuthorization returns it) as UTF-8 bytes on success
TW_EXPORT_STATIC_METHOD
struct TWStoredKeyResultData* _Nonnull TWEthereumMessageSignerSignEip7702AuthorizationWithStoredKey(const struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull chainId, TWString* _Nonnull contractAddress, TWData* _Nonnull nonce);

TW_EXTERN_C_END
