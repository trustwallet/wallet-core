// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
//
// Signing with a StoredKey account (the key never leaves the library) through the C interface: each
// result must be byte-identical to signing with the exported key through the existing API.

#include "HexCoding.h"
#include "proto/Tron.pb.h"

#include <TrustWalletCore/TWTronMessageSigner.h>

#include "TestUtilities.h"
#include <gtest/gtest.h>

namespace TW::Tron::sealed_signer_tests {

// Private key of TWTronMessageSigner.SignAndVerifyLegacy.
static const char* gPrivateKey = "75065f100e38d3f3b4c5c4235834ba8216de62272a4f03532c44b31a5734360a";

// A transfer with the fixed block reference of TronSigner.SignTransfer, so the output is deterministic.
static Proto::SigningInput transferInput(const std::string& owner) {
    Proto::SigningInput input;
    auto& transaction = *input.mutable_transaction();
    auto& transfer = *transaction.mutable_transfer();
    transfer.set_owner_address(owner);
    transfer.set_to_address("THTR75o8xXAgCTQqpiot2AFRAjvW1tSbVV");
    transfer.set_amount(2000000);
    transaction.set_timestamp(1539295479000);
    transaction.set_expiration(1539295479000 + 10 * 60 * 60 * 1000);
    auto& blockHeader = *transaction.mutable_block_header();
    blockHeader.set_timestamp(1539295479000);
    const auto txTrieRoot = parse_hex("64288c2db0641316762a99dbb02ef7c90f968b60f9f2e410835980614332f86d");
    blockHeader.set_tx_trie_root(txTrieRoot.data(), txTrieRoot.size());
    const auto parentHash = parse_hex("00000000002f7b3af4f5f8b9e23a30c530f719f165b742e7358536b280eead2d");
    blockHeader.set_parent_hash(parentHash.data(), parentHash.size());
    blockHeader.set_number(3111739);
    const auto witnessAddress = parse_hex("415863f6091b8e71766da808b1dd3159790f61de7d");
    blockHeader.set_witness_address(witnessAddress.data(), witnessAddress.size());
    blockHeader.set_version(3);
    return input;
}

TEST(TWSealedSignerTron, SignTransaction) {
    const StoredKeyAccount account(gPrivateKey, TWCoinTypeTron);
    auto input = transferInput(TWStringUTF8Bytes(account.address.get()));

    Proto::SigningOutput output;
    TWStoredKeyError storedKeyError = TWStoredKeyErrorInternal;
    ANY_SIGN_WITH_STORED_KEY(input, TWCoinTypeTron, account.key.get(), account.address.get(), account.password.get());
    ASSERT_EQ(storedKeyError, TWStoredKeyErrorOk);
    EXPECT_EQ(output.error(), Common::Proto::OK) << output.error_message();
    const auto withStoredKey = output.SerializeAsString();

    const auto key = parse_hex(gPrivateKey);
    input.set_private_key(key.data(), key.size());
    output.Clear();
    ANY_SIGN(input, TWCoinTypeTron);
    EXPECT_EQ(hex(withStoredKey), hex(output.SerializeAsString()));

    // A `raw_json` whose txID is not the hash of its transaction is refused by the signer, which
    // reports it in the output, as for TWAnySignerSign.
    Proto::SigningInput rawJson;
    rawJson.set_raw_json(R"({"txID":"546a3d07164c624809cf4e564a083a7a7974bb3c4eff6bb3e278b0ca21083fcb","raw_data":)" +
                         nlohmann::json::parse(output.json())["raw_data"].dump() + "}");
    output.Clear();
    ANY_SIGN_WITH_STORED_KEY(rawJson, TWCoinTypeTron, account.key.get(), account.address.get(), account.password.get());
    ASSERT_EQ(storedKeyError, TWStoredKeyErrorOk);
    EXPECT_EQ(output.error(), Common::Proto::Error_tx_hash_mismatch);
    EXPECT_TRUE(output.signature().empty());
}

TEST(TWSealedSignerTron, SignTransactionRefusesInputWithKey) {
    const StoredKeyAccount account(gPrivateKey, TWCoinTypeTron);
    auto input = transferInput(TWStringUTF8Bytes(account.address.get()));
    const auto key = parse_hex(gPrivateKey);
    input.set_private_key(key.data(), key.size());

    Proto::SigningOutput output;
    TWStoredKeyError storedKeyError = TWStoredKeyErrorOk;
    ANY_SIGN_WITH_STORED_KEY(input, TWCoinTypeTron, account.key.get(), account.address.get(), account.password.get());
    EXPECT_EQ(storedKeyError, TWStoredKeyErrorInvalidInput);
}

TEST(TWSealedSignerTron, SignMessage) {
    const StoredKeyAccount account(gPrivateKey, TWCoinTypeTron);
    for (const std::string text : {"Hello World", "", "你好"}) {
        const auto message = TW::data(text);
        const auto messageData = WRAPD(TWDataCreateWithBytes(message.data(), message.size()));
        const auto signature = storedKeyResultData(TWTronMessageSignerSignMessageWithStoredKey(account.key.get(), TWCoinTypeTron, account.address.get(), account.password.get(), messageData.get()));

        const auto expected = WRAPS(TWTronMessageSignerSignMessage(account.privateKey.get(), STRING(text.c_str()).get()));
        EXPECT_EQ(hex(signature), TWStringUTF8Bytes(expected.get())) << text;
    }

    const auto message = DATA("68656c6c6f");
    EXPECT_EQ(storedKeyResultError(TWTronMessageSignerSignMessageWithStoredKey(account.key.get(), TWCoinTypeEthereum, account.address.get(), account.password.get(), message.get())), TWStoredKeyErrorUnsupportedCoin);
}

} // namespace TW::Tron::sealed_signer_tests
