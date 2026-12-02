// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <TrustWalletCore/TWSolanaMessageSigner.h>
#include <TrustWalletCore/TWSolanaTransaction.h>

#include "PrivateKey.h"

TWData* _Nullable TWSolanaMessageSignerSignMessage(const struct TWPrivateKey* _Nonnull privateKey, TWData* _Nonnull message) {
    // Bytes that are exactly a transaction message would get a transaction signature: refuse them.
    if (TWSolanaTransactionIsTransactionMessage(message)) {
        return nullptr;
    }
    try {
        const auto& bytes = *reinterpret_cast<const TW::Data*>(message);
        const auto signature = privateKey->impl.sign(bytes, TWCurveED25519);
        if (signature.size() != 64) {
            return nullptr;
        }
        return TWDataCreateWithBytes(signature.data(), signature.size());
    } catch (...) {
        return nullptr;
    }
}
