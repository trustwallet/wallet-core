// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
//
// Signing with a TWPrivateKey handle (the caller never copies the key bytes) through the C interface:
// each result must be byte-identical to signing with the key bytes through the existing API.

#include "Base58.h"
#include "HexCoding.h"
#include "PrivateKey.h"
#include "proto/Solana.pb.h"

#include <optional>

#include <TrustWalletCore/TWPrivateKey.h>
#include <TrustWalletCore/TWSolanaMessageSigner.h>

#include "TestUtilities.h"
#include <gtest/gtest.h>

namespace TW::Solana::sealed_signer_tests {

static const char* gPrivateKey = "947dd69af402e7f48da1b845dfc1df6be593d01a0d8274bd03ec56712e7164e8";

static Proto::SigningInput transferInput(bool v0) {
    Proto::SigningInput input;
    input.set_recent_blockhash("8oFmGuWUpsy8h8WP8AXTp3yhcLt4gQJRG5GxNcK7jfhX");
    input.set_v0_msg(v0);
    auto& transfer = *input.mutable_transfer_transaction();
    transfer.set_recipient("EN2sCsJ1WDV8UFqsiTXHcUPUxQ4juE71eCknHYYMifkd");
    transfer.set_value(42000);
    return input;
}

// The unsigned message bytes of a transaction (what its signature covers).
static Data transactionMessage(const Proto::SigningInput& keyless) {
    auto input = keyless;
    const auto key = parse_hex(gPrivateKey);
    input.set_private_key(key.data(), key.size());
    Proto::SigningOutput output;
    ANY_SIGN(input, TWCoinTypeSolana);
    return Base58::decode(output.unsigned_tx());
}

static std::shared_ptr<TWPrivateKey> privateKey() {
    return WRAP(TWPrivateKey, TWPrivateKeyCreateWithData(DATA(gPrivateKey).get()));
}

// The signature, or nothing if the message is refused.
static std::optional<Data> signMessage(const Data& message) {
    const auto messageData = WRAPD(TWDataCreateWithBytes(message.data(), message.size()));
    TWData* signature = TWSolanaMessageSignerSignMessage(privateKey().get(), messageData.get());
    if (signature == nullptr) {
        return std::nullopt;
    }
    Data bytes = *reinterpret_cast<const Data*>(signature);
    TWDataDelete(signature);
    return bytes;
}

static Data rawSignature(const Data& message) {
    return PrivateKey(parse_hex(gPrivateKey)).sign(message, TWCurveED25519);
}

TEST(TWSealedSignerSolana, SignTransaction) {
    const auto key = privateKey();
    for (const bool v0 : {false, true}) {
        auto input = transferInput(v0);

        Proto::SigningOutput output;
        bool refused = true;
        ANY_SIGN_WITH_PRIVATE_KEY(input, TWCoinTypeSolana, key.get());
        ASSERT_FALSE(refused) << v0;
        EXPECT_EQ(output.error(), Common::Proto::OK) << output.error_message();
        const auto withPrivateKey = output.SerializeAsString();

        const auto keyBytes = parse_hex(gPrivateKey);
        input.set_private_key(keyBytes.data(), keyBytes.size());
        output.Clear();
        ANY_SIGN(input, TWCoinTypeSolana);
        EXPECT_EQ(hex(withPrivateKey), hex(output.SerializeAsString())) << v0;
    }
}

// Every key field must be empty, so the given key is the only one that signs.
TEST(TWSealedSignerSolana, SignTransactionRefusesInputWithKey) {
    const auto key = parse_hex(gPrivateKey);
    auto withKey = transferInput(false);
    withKey.set_private_key(key.data(), key.size());
    auto withFeePayerKey = transferInput(false);
    withFeePayerKey.set_fee_payer_private_key(key.data(), key.size());
    Proto::SigningInput withNonceKey;
    withNonceKey.set_recent_blockhash("8oFmGuWUpsy8h8WP8AXTp3yhcLt4gQJRG5GxNcK7jfhX");
    withNonceKey.mutable_create_nonce_account()->set_rent(10000000);
    withNonceKey.mutable_create_nonce_account()->set_nonce_account_private_key(key.data(), key.size());

    for (const auto& input : {withKey, withFeePayerKey, withNonceKey}) {
        Proto::SigningOutput output;
        bool refused = false;
        ANY_SIGN_WITH_PRIVATE_KEY(input, TWCoinTypeSolana, privateKey().get());
        EXPECT_TRUE(refused);
    }
}

// Raw ed25519 over the message bytes, as the app signs dApp messages, for text and any other bytes.
TEST(TWSealedSignerSolana, SignMessage) {
    for (const auto& message : {TW::data(std::string("Hello Trust Wallet")), Data(), parse_hex("00ff80fe")}) {
        const auto signature = signMessage(message);
        ASSERT_TRUE(signature) << hex(message);
        EXPECT_EQ(hex(*signature), hex(rawSignature(message))) << hex(message);
    }
}

// A "message" that is exactly a transaction message is refused, so a dApp cannot get a transaction
// signed this way. The same bytes padded are not a transaction message and are signed, as in the app.
TEST(TWSealedSignerSolana, SignMessageRefusesTransactionMessage) {
    for (const bool v0 : {false, true}) {
        const auto txMessage = transactionMessage(transferInput(v0));
        EXPECT_FALSE(signMessage(txMessage)) << v0;

        auto padded = txMessage;
        padded.push_back(0);
        const auto signature = signMessage(padded);
        ASSERT_TRUE(signature) << v0;
        EXPECT_EQ(hex(*signature), hex(rawSignature(padded)));
    }
}

} // namespace TW::Solana::sealed_signer_tests
