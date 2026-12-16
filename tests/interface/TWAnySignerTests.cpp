// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <TrustWalletCore/TWAnySigner.h>

#include "Coin.h"
#include "TestUtilities.h"
#include <gtest/gtest.h>

using namespace TW;

namespace {

const auto gKey = DATA("1111111111111111111111111111111111111111111111111111111111111111");

bool signsToNull(const char* json, TWCoinType coin) {
    const auto input = STRING(json);
    auto* result = TWAnySignerSignJSON(input.get(), gKey.get(), coin);
    if (result == nullptr) {
        return true;
    }
    TWStringDelete(result);
    return false;
}

} // namespace

TEST(TWAnySignerSignJSON, MalformedReturnsNull) {
    for (const auto coin : getCoinTypes()) {
        if (!TWAnySignerSupportsJSON(coin)) {
            continue;
        }
        EXPECT_TRUE(signsToNull("not json", coin)) << "coin " << coin;
    }
}

TEST(TWAnySignerSignJSON, TezosInvalidOperationReturnsNull) {
    EXPECT_TRUE(signsToNull("{}", TWCoinTypeTezos));
}

TEST(TWAnySignerSignJSON, AlgorandInvalidAddressReturnsNull) {
    EXPECT_TRUE(signsToNull(R"({"transfer":{"toAddress":"bad","amount":"1"}})", TWCoinTypeAlgorand));
}
