// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <TrustWalletCore/TWAnySigner.h>

#include "Coin.h"

using namespace TW;

TWData* _Nonnull TWAnySignerSign(TWData* _Nonnull data, enum TWCoinType coin) {
    const Data& dataIn = *(reinterpret_cast<const Data*>(data));
    Data dataOut;
    TW::anyCoinSign(coin, dataIn, dataOut);
    return TWDataCreateWithBytes(dataOut.data(), dataOut.size());
}

TWString *_Nullable TWAnySignerSignJSON(TWString *_Nonnull json, TWData *_Nonnull key, enum TWCoinType coin) {
    const Data& keyData = *(reinterpret_cast<const Data*>(key));
    const std::string& jsonString = *(reinterpret_cast<const std::string*>(json));
    try {
        const auto result = TW::anySignJSON(coin, jsonString, keyData);
        if (result.isFailure()) {
            return nullptr;
        }
        return TWStringCreateWithUTF8Bytes(result.payload().c_str());
    } catch (...) {
        return nullptr;
    }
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

TWData* _Nullable TWAnySignerSignWithPrivateKey(TWData* _Nonnull input, enum TWCoinType coin, const struct TWPrivateKey* _Nonnull key) {
    if (!TW::supportsSigningWithPrivateKey(coin)) {
        return nullptr;
    }
    const Data& dataIn = *static_cast<const Data*>(input);
    Data dataOut;
    TW::anyCoinSignWithPrivateKey(coin, dataIn, key->impl, dataOut);
    if (dataOut.empty()) {
        return nullptr;
    }
    return TWDataCreateWithBytes(dataOut.data(), dataOut.size());
}
