// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include "EOS/Asset.h"
#include "HexCoding.h"

#include <gtest/gtest.h>

namespace TW::EOS::tests {

TEST(EOSAsset, Serialization) {
    Data buf;
    Asset(5000, 3, "BRAVO").serialize(buf);
    ASSERT_EQ(hex(buf), "881300000000000003425241564f0000");

    buf.clear();
    Asset(90000, 3, "BRAVO").serialize(buf);
    ASSERT_EQ(hex(buf), "905f01000000000003425241564f0000");

    buf.clear();
    Asset(1000, 3, "BRAVO").serialize(buf);
    ASSERT_EQ(hex(buf), "e80300000000000003425241564f0000");

    std::string assetStr = "3.141 PI";
    ASSERT_EQ(Asset::fromString(assetStr).string(), assetStr);

    // add tests for negative amounts, fractional amounts
}

TEST(EOSAsset, StringNonDefaultDecimals) {
    // Regression: string() used a hardcoded precision of 10^3, producing a
    // wrong representation for assets with decimals other than 3.
    ASSERT_EQ(Asset(201234, 4, "TKN").string(), "20.1234 TKN");
    ASSERT_EQ(Asset(10000, 4, "EOS").string(), "1.0000 EOS");
    ASSERT_EQ(Asset(5001, 3, "XYZ").string(), "5.001 XYZ");
    ASSERT_EQ(Asset(-201234, 4, "TKN").string(), "-20.1234 TKN");
    ASSERT_EQ(Asset::fromString("20.1234 TKN").string(), "20.1234 TKN");
    ASSERT_EQ(Asset::fromString("-20.1234 TKN").string(), "-20.1234 TKN");
}

} // namespace TW::EOS::tests
