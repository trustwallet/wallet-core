// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
//
// Signing with a StoredKey account (the key never leaves the library) through the C interface: each
// result must be byte-identical to signing with the exported key through the existing API.

#include "Base58.h"
#include "HexCoding.h"
#include "PrivateKey.h"
#include "Solana/TransactionMessage.h"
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

// Parity with the app rule (SC-140951): the vectors of mobile-monorepo
// `solana-transaction-message.parity.test.ts` (Kotlin TestSolanaTransactionMessage).
static Data legacyTransferMessage(byte numRequiredSignatures = 1, byte programIndex = 2) {
    Data m{numRequiredSignatures, 0, 1, 3};
    for (const byte fill : {1, 2, 0, 3}) {
        m.insert(m.end(), 32, fill);
    }
    append(m, Data{1, programIndex, 2, 0, 1, 12});
    append(m, Data{2, 0, 0, 0, 0xe8, 3, 0, 0, 0, 0, 0, 0});
    return m;
}

static Data v0MessageWithLookup(byte accountIndex = 2, byte programIndex = 1) {
    Data m{0x80, 1, 0, 1, 2};
    for (const byte fill : {1, 0, 3}) {
        m.insert(m.end(), 32, fill);
    }
    append(m, Data{1, programIndex, 2, 0, accountIndex, 0});
    m.push_back(1);
    m.insert(m.end(), 32, 9);
    append(m, Data{1, 0, 0});
    return m;
}

TEST(SolanaTransactionMessage, MatchesAppRule) {
    const auto dappMessage = Base58::decode("hRVNTcYhAHz6jnDZ77Vyz998wVUKdtREqYLt5dMDk1Qg7JNgVC3Tf8ZH1AsRbdQSufdXvCjbYRoBjGwNQNMwXZYkBFgRcfYFxyTvTxkhSEw537AUkEHC7Qc5rrQK1b65QEnpn5z4vqeuhzBWiJ4c8J3x6HRyS5WLA8CyeTegbs7hGpBJkgNxahKTYVXKeZBA1F6NoZ31cGyJih68Myf4qZVo5x7JL8Vzic6JZXwP6855tRRKb7ctWdqT7MNCJcJEFiapnpfYZZEfUqok9hGr7dgFkohoE8MdS6zHhBc9qqAPCmHwzbkL6NC9o61hVd5joUvKtAw43c93RByzueSoUv8BeLMBLgdKgufh3j2EFVjh5QTNmXzLSPBLj2qdDTyoqgPujc4rneUBHdTZPCcb5AzzWssvs6hoJ5U9ewjjR216ZB7DQnU2f4xPuHrUqUzh4MU2Geqj7YZKVeRDWmLhihEpeV5ie4UBZxCkZfAvYv4rhskMdmG24zyB29DWAarkbztWNS6JF88Piit7dHb4KBNzP4ZtyoBoTk9Nqt9LQBAS7B498wy7mFnepsvXrc919HvSMj4XNnf3DPvKNN1UUKejv9p2wudmn9UL1sHQTnvJKsduRBVhjGAUCZKx6B41mJHr44iBDy7cjYPu2jmeq7gDMsC4kDeLDFbPLFgVEQr4kT6JeYDUZmyvLj5KNS85BHi8czckhJMf1Z8gr5pJgMGgdiBxEubau6NU1jEwC4zb9dbNCR9kLAibPj9HPcRW46jANvsEojawJ2MCU2HLyaHS");
    ASSERT_FALSE(dappMessage.empty());
    EXPECT_TRUE(isTransactionMessage(dappMessage));
    EXPECT_TRUE(isTransactionMessage(legacyTransferMessage()));
    EXPECT_TRUE(isTransactionMessage(v0MessageWithLookup()));

    EXPECT_FALSE(isTransactionMessage(v0MessageWithLookup(/*accountIndex*/ 3)));    // past lookup keys
    EXPECT_FALSE(isTransactionMessage(v0MessageWithLookup(2, /*programIndex*/ 2))); // program in lookup table
    auto v1 = v0MessageWithLookup();
    v1[0] = 0x81;
    EXPECT_FALSE(isTransactionMessage(v1)); // unsupported version
    EXPECT_FALSE(isTransactionMessage(TW::data(std::string("Sign in to example.com"))));
    EXPECT_FALSE(isTransactionMessage(Data()));
    EXPECT_FALSE(isTransactionMessage(Data(32, 7)));
    const auto wcMessage = Base58::decode("X3CUgCGzyn43DTAbUKnTMDzcGWMooJT2hPSZinjfN1QUgVNYYfeoJ5zg6i4MY6ZgL16UZzMCKew");
    ASSERT_FALSE(wcMessage.empty());
    EXPECT_FALSE(isTransactionMessage(wcMessage)); // WalletConnect signMessage
    auto offchain = TW::data(std::string("\xff" "solana offchain"));
    append(offchain, legacyTransferMessage());
    EXPECT_FALSE(isTransactionMessage(offchain)); // off-chain message
    const auto legacy = legacyTransferMessage();
    EXPECT_FALSE(isTransactionMessage(Data(legacy.begin(), legacy.end() - 1))); // missing byte
    EXPECT_FALSE(isTransactionMessage(legacyTransferMessage(/*numRequiredSignatures*/ 0)));
    EXPECT_FALSE(isTransactionMessage(legacyTransferMessage(1, /*programIndex*/ 3)));
}

} // namespace TW::Solana::sealed_signer_tests
