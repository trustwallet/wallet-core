// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <TrustWalletCore/TWTronMessageSigner.h>
#include "HexCoding.h"
#include "Keystore/StoredKeySigning.h"
#include "Tron/MessageSigner.h"

TWString* _Nonnull TWTronMessageSignerSignMessage(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull message) {
    try {
        const auto signature = TW::Tron::MessageSigner::signMessage(privateKey->impl, TWStringUTF8Bytes(message));
        return TWStringCreateWithUTF8Bytes(signature.c_str());
    } catch (...) {
        return TWStringCreateWithUTF8Bytes("");
    }
}

bool TWTronMessageSignerVerifyMessage(const struct TWPublicKey* _Nonnull publicKey, TWString* _Nonnull message, TWString* _Nonnull signature) {
    return TW::Tron::MessageSigner::verifyMessage(publicKey->impl, TWStringUTF8Bytes(message), TWStringUTF8Bytes(signature));
}

struct TWStoredKeyResultData* _Nonnull TWTronMessageSignerSignMessageWithStoredKey(const struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull message) {
    using TW::Keystore::StoredKeyResult;
    if (coin != TWCoinTypeTron) {
        return TW::Keystore::newResult(StoredKeyResult::failure(TWStoredKeyErrorUnsupportedCoin, "coin is not Tron"));
    }
    const auto& bytes = *static_cast<const TW::Data*>(message);
    const std::string messageString(bytes.begin(), bytes.end());
    return TW::Keystore::withStoredKey(key, coin, TWStringUTF8Bytes(address), *static_cast<const TW::Data*>(password), [&messageString](const TW::PrivateKey& privateKey) {
        auto signature = TW::parse_hex(TW::Tron::MessageSigner::signMessage(privateKey, messageString));
        if (signature.size() != 65) {
            return StoredKeyResult::failure(TWStoredKeyErrorSigningFailed, "signer returned no signature");
        }
        return StoredKeyResult::success(std::move(signature));
    });
}
