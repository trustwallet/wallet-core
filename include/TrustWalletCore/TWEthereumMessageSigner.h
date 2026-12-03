// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#pragma once

#include "TWBase.h"
#include "TWData.h"
#include "TWString.h"
#include "TWPrivateKey.h"
#include "TWPublicKey.h"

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

/// Biz smart-account signature: signs the hash of \TWBizGetEncodedHash computed with `sender` = the
/// Ethereum address of `privateKey`, as \TWBizGetSignedHash does, so the signature can only authorize
/// operations of that account itself. Unlike \TWBizGetSignedHash, the key is never passed as a string.
///
/// \param privateKey Non-null pointer to the private key used for signing
/// \param chainId Non-null block of data, chain id (big endian)
/// \param codeAddress Non-null string, Biz contract address
/// \param codeName Non-null string, Biz contract name
/// \param codeVersion Non-null string, Biz contract version
/// \param typeHash Non-null string, type hash
/// \param domainSeparatorHash Non-null string, domain separator hash
/// \param userOpHash Non-null string, hash to wrap (UserOperation hash or EIP-712 hash)
/// \returns the 65-byte signature r || s || v (v = 27/28), or null on invalid input.
TW_EXPORT_STATIC_METHOD
TWData* _Nullable TWEthereumMessageSignerSignBizUserOpHash(const struct TWPrivateKey* _Nonnull privateKey, TWData* _Nonnull chainId, TWString* _Nonnull codeAddress, TWString* _Nonnull codeName, TWString* _Nonnull codeVersion, TWString* _Nonnull typeHash, TWString* _Nonnull domainSeparatorHash, TWString* _Nonnull userOpHash);

/// EIP-7702 authorization: delegates the account of `privateKey` to `contractAddress`, as
/// \TWEip7702SignAuthorization does. Unlike \TWEip7702SignAuthorization, the key is never passed as a
/// string, and chain id 0 (an authorization valid on every chain) is refused.
///
/// \param privateKey Non-null pointer to the private key used for signing
/// \param chainId Non-null block of data, chain id (big endian), not zero or empty
/// \param contractAddress Non-null string, address of the contract the account delegates to
/// \param nonce Non-null block of data, account nonce (big endian)
/// \returns the signed authorization JSON (as \TWEip7702SignAuthorization returns it), or null on
///          invalid input.
TW_EXPORT_STATIC_METHOD
TWString* _Nullable TWEthereumMessageSignerSignEip7702Authorization(const struct TWPrivateKey* _Nonnull privateKey, TWData* _Nonnull chainId, TWString* _Nonnull contractAddress, TWData* _Nonnull nonce);

/// Verify signature for a message.
///
/// \param pubKey: pubKey that will verify and recover the message from the signature
/// \param message: the message signed (without prefix)
/// \param signature: in Hex-encoded form.
/// \returns false on any invalid input (does not throw), true if the message can be recovered from the signature
TW_EXPORT_STATIC_METHOD
bool TWEthereumMessageSignerVerifyMessage(const struct TWPublicKey* _Nonnull pubKey, TWString* _Nonnull message, TWString* _Nonnull signature);

TW_EXTERN_C_END
