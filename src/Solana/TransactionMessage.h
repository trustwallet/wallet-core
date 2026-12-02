// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#pragma once

#include "Data.h"

namespace TW::Solana {

/// Whether `message` is exactly a Solana transaction message: a complete legacy or v0 message that
/// passes the validator's header / index rules and uses up every byte. Signing such bytes as a message
/// would produce a transaction signature. Same rule as the App (SC-140951, `solana-transaction-message.ts`).
bool isTransactionMessage(const Data& message);

} // namespace TW::Solana
