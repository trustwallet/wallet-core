// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
//
// Signing with a StoredKey account (the key never leaves the library) through the C interface: each
// result must be byte-identical to signing with the exported key through the existing API.

#include "HexCoding.h"
#include "proto/Ethereum.pb.h"
#include "uint256.h"

#include <TrustWalletCore/TWBiz.h>
#include <TrustWalletCore/TWEip7702.h>
#include <TrustWalletCore/TWEthereumMessageSigner.h>

#include "TestUtilities.h"
#include <gtest/gtest.h>

namespace TW::Ethereum::sealed_signer_tests {

// Private key of the EIP-7702 SignAuthorization fixture (TWBarzTests).
static const char* gPrivateKey = "947dd69af402e7f48da1b845dfc1df6be593d01a0d8274bd03ec56712e7164e8";
static const char* gTypedData = R"({"types":{"EIP712Domain":[{"name":"name","type":"string"},{"name":"version","type":"string"},{"name":"chainId","type":"uint256"},{"name":"verifyingContract","type":"address"}],"Person":[{"name":"name","type":"string"},{"name":"wallet","type":"address"}],"Mail":[{"name":"from","type":"Person"},{"name":"to","type":"Person"},{"name":"contents","type":"string"}]},"primaryType":"Mail","domain":{"name":"Ether Mail","version":"1","chainId":1,"verifyingContract":"0xCcCCccccCCCCcCCCCCCcCcCccCcCCCcCcccccccC"},"message":{"from":{"name":"Cow","wallet":"0xCD2a3d9F938E13CD947Ec05AbC7FE734Df8DD826"},"to":{"name":"Bob","wallet":"0xbBbBBBBbbBBBbbbBbbBbbbbBBbBbbbbBbBbbBBbB"},"contents":"Hello, Bob!"}})";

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

static std::shared_ptr<TWData> bigEndian(uint64_t value) {
    const auto bytes = store(uint256_t(value));
    return WRAPD(TWDataCreateWithBytes(bytes.data(), bytes.size()));
}

TEST(TWSealedSignerEthereum, SignTransaction) {
    for (const auto& [coin, chainId] : {std::pair{TWCoinTypeEthereum, 1ull}, std::pair{TWCoinTypeSmartChain, 56ull}}) {
        const StoredKeyAccount account(gPrivateKey, coin);
        auto input = transferInput(chainId);

        Proto::SigningOutput output;
        TWStoredKeyError storedKeyError = TWStoredKeyErrorInternal;
        ANY_SIGN_WITH_STORED_KEY(input, coin, account.key.get(), account.address.get(), account.password.get());
        ASSERT_EQ(storedKeyError, TWStoredKeyErrorOk) << coin;
        EXPECT_EQ(output.error(), Common::Proto::OK) << output.error_message();
        const auto withStoredKey = output.SerializeAsString();

        const auto key = parse_hex(gPrivateKey);
        input.set_private_key(key.data(), key.size());
        output.Clear();
        ANY_SIGN(input, coin);
        EXPECT_EQ(hex(withStoredKey), hex(output.SerializeAsString())) << coin;
    }
}

TEST(TWSealedSignerEthereum, SignTransactionRefusesInputWithKey) {
    const StoredKeyAccount account(gPrivateKey, TWCoinTypeEthereum);
    auto input = transferInput(1);
    const auto key = parse_hex(gPrivateKey);
    input.set_private_key(key.data(), key.size());

    Proto::SigningOutput output;
    TWStoredKeyError storedKeyError = TWStoredKeyErrorOk;
    ANY_SIGN_WITH_STORED_KEY(input, TWCoinTypeEthereum, account.key.get(), account.address.get(), account.password.get());
    EXPECT_EQ(storedKeyError, TWStoredKeyErrorInvalidInput);
}

TEST(TWSealedSignerEthereum, SignMessage) {
    const StoredKeyAccount account(gPrivateKey, TWCoinTypeEthereum);
    // Text, empty, and binary messages (the app hex-decodes those) are all signed as raw bytes.
    for (const auto& message : {TW::data(std::string("Hello Trust Wallet")), Data(), parse_hex("deadbeef00ff")}) {
        const auto messageData = WRAPD(TWDataCreateWithBytes(message.data(), message.size()));
        const auto signature = storedKeyResultData(TWEthereumMessageSignerSignMessageWithStoredKey(account.key.get(), TWCoinTypeEthereum, account.address.get(), account.password.get(), messageData.get()));

        const auto expected = WRAPS(TWEthereumMessageSignerSignMessage(account.privateKey.get(), STRING(hexEncoded(message).c_str()).get()));
        EXPECT_EQ(hex(signature), hex(parse_hex(TWStringUTF8Bytes(expected.get())))) << hex(message);
        EXPECT_EQ(signature.size(), 65ul);
    }
}

TEST(TWSealedSignerEthereum, SignTypedMessage) {
    const StoredKeyAccount account(gPrivateKey, TWCoinTypeEthereum);
    const auto json = STRING(gTypedData);
    const auto signature = storedKeyResultData(TWEthereumMessageSignerSignTypedMessageWithStoredKey(account.key.get(), TWCoinTypeEthereum, account.address.get(), account.password.get(), json.get()));

    const auto expected = WRAPS(TWEthereumMessageSignerSignTypedMessage(account.privateKey.get(), json.get()));
    EXPECT_EQ(hex(signature), hex(parse_hex(TWStringUTF8Bytes(expected.get()))));
    EXPECT_EQ(signature.size(), 65ul);

    const auto malformed = STRING("{not json");
    EXPECT_EQ(storedKeyResultError(TWEthereumMessageSignerSignTypedMessageWithStoredKey(account.key.get(), TWCoinTypeEthereum, account.address.get(), account.password.get(), malformed.get())), TWStoredKeyErrorInvalidInput);
}

// The app's Biz path: TWBizGetEncodedHash with the account as `sender`, then TWBizGetSignedHash.
TEST(TWSealedSignerEthereum, SignBizUserOpHash) {
    const StoredKeyAccount account(gPrivateKey, TWCoinTypeSmartChain);
    const auto chainId = bigEndian(56);
    const auto codeAddress = STRING("0x2e234DAe75C793f67A35089C9d99245E1C58470b");
    const auto codeName = STRING("Biz");
    const auto codeVersion = STRING("v1.0.0");
    const auto typeHash = STRING("0x4f51e7a567f083a31264743067875fc6a7ae45c32c5bd71f6a998c4625b13867");
    const auto domainSeparatorHash = STRING("0xd87cd6ef79d4e2b95e15ce8abf732db51ec771f1ca2edccf22a46c729ac56472");
    const auto userOpHash = STRING("0xf177858c1c500e51f38ffe937bed7e4d3a8678725900be4682d3ce04d97071eb");

    const auto signature = storedKeyResultData(TWEthereumMessageSignerSignBizUserOpHashWithStoredKey(account.key.get(), TWCoinTypeSmartChain, account.address.get(), account.password.get(),
                                                                                                    chainId.get(), codeAddress.get(), codeName.get(), codeVersion.get(), typeHash.get(), domainSeparatorHash.get(), userOpHash.get()));

    const auto encoded = WRAPD(TWBizGetEncodedHash(chainId.get(), codeAddress.get(), codeName.get(), codeVersion.get(), typeHash.get(), domainSeparatorHash.get(), account.address.get(), userOpHash.get()));
    ASSERT_TRUE(encoded);
    const auto expected = WRAPD(TWBizGetSignedHash(STRING(hexEncoded(*reinterpret_cast<const Data*>(encoded.get())).c_str()).get(), STRING(gPrivateKey).get()));
    ASSERT_TRUE(expected);
    EXPECT_EQ(hex(signature), hex(*reinterpret_cast<const Data*>(expected.get())));
}

// The app's EIP-7702 path: TWEip7702SignAuthorization. Nonce 1 is the viem-verified fixture of TWBarzTests.
TEST(TWSealedSignerEthereum, SignEip7702Authorization) {
    const StoredKeyAccount account(gPrivateKey, TWCoinTypeEthereum);
    const auto chainId = bigEndian(1);
    const auto contract = STRING("0xB91aaa96B138A1B1D94c9df4628187132c5F2bf1");
    const auto nonce = bigEndian(1);

    const auto json = storedKeyResultData(TWEthereumMessageSignerSignEip7702AuthorizationWithStoredKey(account.key.get(), TWCoinTypeEthereum, account.address.get(), account.password.get(), chainId.get(), contract.get(), nonce.get()));

    const auto expected = WRAPS(TWEip7702SignAuthorization(chainId.get(), contract.get(), nonce.get(), STRING(gPrivateKey).get()));
    ASSERT_TRUE(expected);
    EXPECT_EQ(std::string(json.begin(), json.end()), TWStringUTF8Bytes(expected.get()));
    EXPECT_NE(std::string(json.begin(), json.end()).find("0x2c39f2f64441dd38c364ee175dc6b9a87f34ca330bce968f6c8e22811e3bb710"), std::string::npos);

    const auto invalidContract = STRING("0x1234");
    EXPECT_EQ(storedKeyResultError(TWEthereumMessageSignerSignEip7702AuthorizationWithStoredKey(account.key.get(), TWCoinTypeEthereum, account.address.get(), account.password.get(), chainId.get(), invalidContract.get(), nonce.get())), TWStoredKeyErrorInvalidInput);
}

TEST(TWSealedSignerEthereum, MessageSignersRefuseOtherCoins) {
    const StoredKeyAccount bitcoin(gPrivateKey, TWCoinTypeBitcoin);
    const auto message = DATA("68656c6c6f");
    EXPECT_EQ(storedKeyResultError(TWEthereumMessageSignerSignMessageWithStoredKey(bitcoin.key.get(), TWCoinTypeBitcoin, bitcoin.address.get(), bitcoin.password.get(), message.get())), TWStoredKeyErrorUnsupportedCoin);
    EXPECT_EQ(storedKeyResultError(TWEthereumMessageSignerSignTypedMessageWithStoredKey(bitcoin.key.get(), TWCoinTypeBitcoin, bitcoin.address.get(), bitcoin.password.get(), STRING(gTypedData).get())), TWStoredKeyErrorUnsupportedCoin);
}

} // namespace TW::Ethereum::sealed_signer_tests
