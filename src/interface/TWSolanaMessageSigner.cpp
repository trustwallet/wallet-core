// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <TrustWalletCore/TWSolanaMessageSigner.h>
#include <TrustWalletCore/TWSolanaTransaction.h>

#include "Keystore/StoredKeySigning.h"

struct TWStoredKeyResultData* _Nonnull TWSolanaMessageSignerSignMessageWithStoredKey(const struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull message) {
    using TW::Keystore::StoredKeyResult;
    if (coin != TWCoinTypeSolana) {
        return TW::Keystore::newResult(StoredKeyResult::failure(TWStoredKeyErrorUnsupportedCoin, "coin is not Solana"));
    }
    // Bytes that are exactly a transaction message would get a transaction signature: refuse them.
    if (TWSolanaTransactionIsTransactionMessage(message)) {
        return TW::Keystore::newResult(StoredKeyResult::failure(TWStoredKeyErrorInvalidInput, "message is a Solana transaction message"));
    }
    const auto& bytes = *static_cast<const TW::Data*>(message);
    return TW::Keystore::withStoredKey(key, coin, TWStringUTF8Bytes(address), *static_cast<const TW::Data*>(password), [&bytes](const TW::PrivateKey& privateKey) {
        auto signature = privateKey.sign(bytes, TWCurveED25519);
        if (signature.size() != 64) {
            return StoredKeyResult::failure(TWStoredKeyErrorSigningFailed, "signature has the wrong length");
        }
        return StoredKeyResult::success(std::move(signature));
    });
}
