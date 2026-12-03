// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
//
// Signing with a TWPrivateKey handle (the caller never copies the key bytes) through the C interface:
// each result must be byte-identical to signing with the key bytes through the existing API.

#include "HexCoding.h"
#include "proto/Ethereum.pb.h"
#include "uint256.h"

#include <TrustWalletCore/TWBiz.h>
#include <TrustWalletCore/TWEip7702.h>
#include <TrustWalletCore/TWCoinType.h>
#include <TrustWalletCore/TWEthereumMessageSigner.h>
#include <TrustWalletCore/TWPrivateKey.h>

#include "TestUtilities.h"
#include <gtest/gtest.h>

namespace TW::Ethereum::sealed_signer_tests {

// Private key of the EIP-7702 SignAuthorization fixture (TWBarzTests).
static const char* gPrivateKey = "947dd69af402e7f48da1b845dfc1df6be593d01a0d8274bd03ec56712e7164e8";

static void setUint(std::string* field, uint64_t value) {
    const auto bytes = store(uint256_t(value));
    field->assign(bytes.begin(), bytes.end());
}

static Proto::SigningInput transferInput(uint64_t chainId) {
    Proto::SigningInput input;
    setUint(input.mutable_chain_id(), chainId);
    setUint(input.mutable_nonce(), 9);
    input.set_tx_mode(Proto::Enveloped);
    setUint(input.mutable_max_inclusion_fee_per_gas(), 2000000000);
    setUint(input.mutable_max_fee_per_gas(), 30000000000);
    setUint(input.mutable_gas_limit(), 21000);
    input.set_to_address("0x3535353535353535353535353535353535353535");
    setUint(input.mutable_transaction()->mutable_transfer()->mutable_amount(), 1000000000000000000);
    return input;
}

static std::shared_ptr<TWPrivateKey> privateKey() {
    return WRAP(TWPrivateKey, TWPrivateKeyCreateWithData(DATA(gPrivateKey).get()));
}

static std::shared_ptr<TWData> bigEndian(uint64_t value) {
    const auto bytes = store(uint256_t(value));
    return WRAPD(TWDataCreateWithBytes(bytes.data(), bytes.size()));
}

TEST(TWSealedSignerEthereum, SignTransaction) {
    const auto key = privateKey();
    for (const auto& [coin, chainId] : {std::pair{TWCoinTypeEthereum, 1ull}, std::pair{TWCoinTypeSmartChain, 56ull}}) {
        auto input = transferInput(chainId);

        Proto::SigningOutput output;
        bool refused = true;
        ANY_SIGN_WITH_PRIVATE_KEY(input, coin, key.get());
        ASSERT_FALSE(refused) << coin;
        EXPECT_EQ(output.error(), Common::Proto::OK) << output.error_message();
        const auto withPrivateKey = output.SerializeAsString();

        const auto keyBytes = parse_hex(gPrivateKey);
        input.set_private_key(keyBytes.data(), keyBytes.size());
        output.Clear();
        ANY_SIGN(input, coin);
        EXPECT_EQ(hex(withPrivateKey), hex(output.SerializeAsString())) << coin;
    }
}

TEST(TWSealedSignerEthereum, SignTransactionRefusesInputWithKey) {
    auto input = transferInput(1);
    const auto keyBytes = parse_hex(gPrivateKey);
    input.set_private_key(keyBytes.data(), keyBytes.size());

    Proto::SigningOutput output;
    bool refused = false;
    ANY_SIGN_WITH_PRIVATE_KEY(input, TWCoinTypeEthereum, privateKey().get());
    EXPECT_TRUE(refused);
}

// The app's Biz path: TWBizGetEncodedHash with the key's address as `sender`, then TWBizGetSignedHash.
TEST(TWSealedSignerEthereum, SignBizUserOpHash) {
    const auto key = privateKey();
    const auto chainId = bigEndian(56);
    const auto codeAddress = STRING("0x2e234DAe75C793f67A35089C9d99245E1C58470b");
    const auto codeName = STRING("Biz");
    const auto codeVersion = STRING("v1.0.0");
    const auto typeHash = STRING("0x4f51e7a567f083a31264743067875fc6a7ae45c32c5bd71f6a998c4625b13867");
    const auto domainSeparatorHash = STRING("0xd87cd6ef79d4e2b95e15ce8abf732db51ec771f1ca2edccf22a46c729ac56472");
    const auto userOpHash = STRING("0xf177858c1c500e51f38ffe937bed7e4d3a8678725900be4682d3ce04d97071eb");

    const auto signature = WRAPD(TWEthereumMessageSignerSignBizUserOpHash(key.get(), chainId.get(), codeAddress.get(), codeName.get(), codeVersion.get(), typeHash.get(), domainSeparatorHash.get(), userOpHash.get()));
    ASSERT_TRUE(signature);

    const auto sender = WRAPS(TWCoinTypeDeriveAddress(TWCoinTypeEthereum, key.get()));
    const auto encoded = WRAPD(TWBizGetEncodedHash(chainId.get(), codeAddress.get(), codeName.get(), codeVersion.get(), typeHash.get(), domainSeparatorHash.get(), sender.get(), userOpHash.get()));
    ASSERT_TRUE(encoded);
    const auto expected = WRAPD(TWBizGetSignedHash(STRING(hexEncoded(*reinterpret_cast<const Data*>(encoded.get())).c_str()).get(), STRING(gPrivateKey).get()));
    ASSERT_TRUE(expected);
    EXPECT_EQ(hex(*reinterpret_cast<const Data*>(signature.get())), hex(*reinterpret_cast<const Data*>(expected.get())));
}

// The app's EIP-7702 path: TWEip7702SignAuthorization. Nonce 1 is the viem-verified fixture of TWBarzTests.
TEST(TWSealedSignerEthereum, SignEip7702Authorization) {
    const auto key = privateKey();
    const auto chainId = bigEndian(1);
    const auto contract = STRING("0xB91aaa96B138A1B1D94c9df4628187132c5F2bf1");
    const auto nonce = bigEndian(1);

    const auto json = WRAPS(TWEthereumMessageSignerSignEip7702Authorization(key.get(), chainId.get(), contract.get(), nonce.get()));
    ASSERT_TRUE(json);

    const auto expected = WRAPS(TWEip7702SignAuthorization(chainId.get(), contract.get(), nonce.get(), STRING(gPrivateKey).get()));
    ASSERT_TRUE(expected);
    EXPECT_EQ(std::string(TWStringUTF8Bytes(json.get())), TWStringUTF8Bytes(expected.get()));
    EXPECT_NE(std::string(TWStringUTF8Bytes(json.get())).find("0x2c39f2f64441dd38c364ee175dc6b9a87f34ca330bce968f6c8e22811e3bb710"), std::string::npos);

    const auto invalidContract = STRING("0x1234");
    EXPECT_EQ(TWEthereumMessageSignerSignEip7702Authorization(key.get(), chainId.get(), invalidContract.get(), nonce.get()), nullptr);
}

// Chain id 0 would make the authorization valid on every chain; empty data reads as 0.
TEST(TWSealedSignerEthereum, SignEip7702AuthorizationRefusesChainIdZero) {
    const auto key = privateKey();
    const auto contract = STRING("0xB91aaa96B138A1B1D94c9df4628187132c5F2bf1");
    const auto nonce = bigEndian(1);

    for (const auto& chainId : {bigEndian(0), DATA(""), DATA("0000")}) {
        EXPECT_EQ(TWEthereumMessageSignerSignEip7702Authorization(key.get(), chainId.get(), contract.get(), nonce.get()), nullptr);
    }
}

} // namespace TW::Ethereum::sealed_signer_tests
