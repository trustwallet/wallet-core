// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <TrustWalletCore/TWStoredKeyResultData.h>

#include "../Keystore/StoredKeySigning.h"

#include <memory>

void TWStoredKeyResultDataDelete(struct TWStoredKeyResultData* _Nonnull result) {
    // Takes back ownership handed out by the `*WithStoredKey` functions and frees the result.
    const std::unique_ptr<TWStoredKeyResultData> owned(result);
}

enum TWStoredKeyError TWStoredKeyResultDataError(const struct TWStoredKeyResultData* _Nonnull result) {
    return result->impl.error;
}

TWData* _Nullable TWStoredKeyResultDataData(const struct TWStoredKeyResultData* _Nonnull result) {
    if (!result->impl.ok()) {
        return nullptr;
    }
    return TWDataCreateWithBytes(result->impl.data.data(), result->impl.data.size());
}

TWString* _Nonnull TWStoredKeyResultDataErrorMessage(const struct TWStoredKeyResultData* _Nonnull result) {
    return TWStringCreateWithUTF8Bytes(result->impl.message);
}
