// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
//
// Signing with a StoredKey account (the key never leaves the library) through the C interface: each
// result must be byte-identical to signing with the exported key through the existing API.

#include "Base58.h"
#include "HexCoding.h"
#include "PrivateKey.h"
#include "proto/Solana.pb.h"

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

static Data rawSignature(const Data& message) {
    return PrivateKey(parse_hex(gPrivateKey)).sign(message, TWCurveED25519);
}

TEST(TWSealedSignerSolana, SignTransaction) {
    const StoredKeyAccount account(gPrivateKey, TWCoinTypeSolana);
    for (const bool v0 : {false, true}) {
        auto input = transferInput(v0);

        Proto::SigningOutput output;
        TWStoredKeyError storedKeyError = TWStoredKeyErrorInternal;
        ANY_SIGN_WITH_STORED_KEY(input, TWCoinTypeSolana, account.key.get(), account.address.get(), account.password.get());
        ASSERT_EQ(storedKeyError, TWStoredKeyErrorOk) << v0;
        EXPECT_EQ(output.error(), Common::Proto::OK) << output.error_message();
        const auto withStoredKey = output.SerializeAsString();

        const auto key = parse_hex(gPrivateKey);
        input.set_private_key(key.data(), key.size());
        output.Clear();
        ANY_SIGN(input, TWCoinTypeSolana);
        EXPECT_EQ(hex(withStoredKey), hex(output.SerializeAsString())) << v0;
    }
}

// Every key field must be empty, so the account key is the only one that signs.
TEST(TWSealedSignerSolana, SignTransactionRefusesInputWithKey) {
    const StoredKeyAccount account(gPrivateKey, TWCoinTypeSolana);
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
        TWStoredKeyError storedKeyError = TWStoredKeyErrorOk;
        ANY_SIGN_WITH_STORED_KEY(input, TWCoinTypeSolana, account.key.get(), account.address.get(), account.password.get());
        EXPECT_EQ(storedKeyError, TWStoredKeyErrorInvalidInput);
    }
}

// Raw ed25519 over the message bytes, as the app signs dApp messages, for text and any other bytes.
TEST(TWSealedSignerSolana, SignMessage) {
    const StoredKeyAccount account(gPrivateKey, TWCoinTypeSolana);
    for (const auto& message : {TW::data(std::string("Hello Trust Wallet")), Data(), parse_hex("00ff80fe")}) {
        const auto messageData = WRAPD(TWDataCreateWithBytes(message.data(), message.size()));
        const auto signature = storedKeyResultData(TWSolanaMessageSignerSignMessageWithStoredKey(account.key.get(), TWCoinTypeSolana, account.address.get(), account.password.get(), messageData.get()));
        EXPECT_EQ(hex(signature), hex(rawSignature(message))) << hex(message);
    }

    const auto message = DATA("68656c6c6f");
    EXPECT_EQ(storedKeyResultError(TWSolanaMessageSignerSignMessageWithStoredKey(account.key.get(), TWCoinTypeEthereum, account.address.get(), account.password.get(), message.get())), TWStoredKeyErrorUnsupportedCoin);
}

// A "message" that is exactly a transaction message is refused before the keystore is decrypted (a
// wrong password is never reached), so a dApp cannot get a transaction signed this way. The same bytes
// padded or truncated are not a transaction message and are signed, as in the app.
TEST(TWSealedSignerSolana, SignMessageRefusesTransactionMessage) {
    const StoredKeyAccount account(gPrivateKey, TWCoinTypeSolana);
    const auto wrongPassword = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t*>("wrong"), 5));
    for (const bool v0 : {false, true}) {
        const auto txMessage = transactionMessage(transferInput(v0));
        const auto txMessageData = WRAPD(TWDataCreateWithBytes(txMessage.data(), txMessage.size()));
        EXPECT_EQ(storedKeyResultError(TWSolanaMessageSignerSignMessageWithStoredKey(account.key.get(), TWCoinTypeSolana, account.address.get(), wrongPassword.get(), txMessageData.get())), TWStoredKeyErrorInvalidInput);

        auto padded = txMessage;
        padded.push_back(0);
        const auto paddedData = WRAPD(TWDataCreateWithBytes(padded.data(), padded.size()));
        const auto signature = storedKeyResultData(TWSolanaMessageSignerSignMessageWithStoredKey(account.key.get(), TWCoinTypeSolana, account.address.get(), account.password.get(), paddedData.get()));
        EXPECT_EQ(hex(signature), hex(rawSignature(padded)));
    }
}

} // namespace TW::Solana::sealed_signer_tests
