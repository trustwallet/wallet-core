// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#pragma once

#include "TWBase.h"
#include "TWData.h"
#include "TWPrivateKey.h"

TW_EXTERN_C_BEGIN

/// Solana raw message signing.
TW_EXPORT_STRUCT
struct TWSolanaMessageSigner;

/// Signs the raw message bytes (ed25519, no off-chain message header), as a dApp message is signed.
///
/// Bytes that are exactly a Solana transaction message (see \TWSolanaTransactionIsTransactionMessage)
/// are refused, so this function never produces a transaction signature. No other message is refused.
///
/// \param privateKey Non-null pointer to the private key used for signing
/// \param message Non-null block of data, the raw message bytes
/// \returns the 64-byte ed25519 signature, or null if the message is a transaction message.
TW_EXPORT_STATIC_METHOD
TWData* _Nullable TWSolanaMessageSignerSignMessage(const struct TWPrivateKey* _Nonnull privateKey, TWData* _Nonnull message);

TW_EXTERN_C_END
