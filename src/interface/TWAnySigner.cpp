// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <TrustWalletCore/TWAnySigner.h>

#include "Coin.h"
#include "Keystore/StoredKeySigning.h"

using namespace TW;

TWData* _Nonnull TWAnySignerSign(TWData* _Nonnull data, enum TWCoinType coin) {
    const Data& dataIn = *(reinterpret_cast<const Data*>(data));
    Data dataOut;
    TW::anyCoinSign(coin, dataIn, dataOut);
    return TWDataCreateWithBytes(dataOut.data(), dataOut.size());
}

TWString *_Nonnull TWAnySignerSignJSON(TWString *_Nonnull json, TWData *_Nonnull key, enum TWCoinType coin) {
    const Data& keyData = *(reinterpret_cast<const Data*>(key));
    const std::string& jsonString = *(reinterpret_cast<const std::string*>(json));
    auto result = TW::anySignJSON(coin, jsonString, keyData);
    return TWStringCreateWithUTF8Bytes(result.c_str());
}
extern bool TWAnySignerSupportsJSON(enum TWCoinType coin) {
    return TW::supportsJSONSigning(coin);
}

TWData* _Nonnull TWAnySignerPlan(TWData* _Nonnull data, enum TWCoinType coin) {
    const Data& dataIn = *(reinterpret_cast<const Data*>(data));
    Data dataOut;
    TW::anyCoinPlan(coin, dataIn, dataOut);
    return TWDataCreateWithBytes(dataOut.data(), dataOut.size());
}

struct TWStoredKeyResultData* _Nonnull TWAnySignerSignWithStoredKey(TWData* _Nonnull input, enum TWCoinType coin, const struct TWStoredKey* _Nonnull key, TWString* _Nonnull address, TWData* _Nonnull password) {
    using TW::Keystore::StoredKeyResult;
    if (!TW::supportsSigningWithPrivateKey(coin)) {
        return TW::Keystore::newResult(StoredKeyResult::failure(TWStoredKeyErrorUnsupportedCoin, "coin does not support signing with a stored key"));
    }
    const Data& dataIn = *static_cast<const Data*>(input);
    return TW::Keystore::withStoredKey(key, coin, TWStringUTF8Bytes(address), *static_cast<const TW::Data*>(password), [coin, &dataIn](const PrivateKey& privateKey) {
        Data dataOut;
        TW::anyCoinSignWithPrivateKey(coin, dataIn, privateKey, dataOut);
        if (dataOut.empty()) {
            return StoredKeyResult::failure(TWStoredKeyErrorInvalidInput, "signing input does not parse or carries a private key");
        }
        return StoredKeyResult::success(std::move(dataOut));
    });
}
