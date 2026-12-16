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

std::string signJSON(const char* json, TWCoinType coin) {
    const auto input = STRING(json);
    const auto result = WRAPS(TWAnySignerSignJSON(input.get(), gKey.get(), coin));
    return TWStringUTF8Bytes(result.get());
}

} // namespace

TEST(TWAnySignerSignJSON, MalformedReturnsEmpty) {
    for (const auto coin : getCoinTypes()) {
        if (!TWAnySignerSupportsJSON(coin)) {
            continue;
        }
        EXPECT_EQ(signJSON("not json", coin), "") << "coin " << coin;
    }
}

TEST(TWAnySignerSignJSON, TezosInvalidOperationReturnsEmpty) {
    EXPECT_EQ(signJSON("{}", TWCoinTypeTezos), "");
}

TEST(TWAnySignerSignJSON, AlgorandInvalidAddressReturnsEmpty) {
    EXPECT_EQ(signJSON(R"({"transfer":{"toAddress":"bad","amount":"1"}})", TWCoinTypeAlgorand), "");
}
