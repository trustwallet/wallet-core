// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
//
// Key selection and errors of `withStoredKey`, shared by every `*WithStoredKey` function. The chain
// signers are tested in tests/chains/<Chain>/TWSealedSignerTests.cpp.

#include "Coin.h"
#include "HexCoding.h"
#include "Keystore/EncryptionParameters.h"
#include "Keystore/StoredKeySigning.h"

#include "TestUtilities.h"
#include <gtest/gtest.h>

#include <stdexcept>

namespace TW::Keystore::signing_tests {

static const auto gPassword = TW::data(std::string("password"));
static const auto gWrongPassword = TW::data(std::string("wrong"));
static const char* gMnemonic = "team engine square letter hero song dizzy scrub tornado fabric divert saddle";
static const auto gRawKey = parse_hex("4646464646464646464646464646464646464646464646464646464646464646");

// Returns the key it is run with, to show which key was selected.
static StoredKeyResult returnKey(const PrivateKey& privateKey) {
    return StoredKeyResult::success(privateKey.bytes);
}

static Account onlyAccount(const StoredKey& key, TWCoinType coin) {
    const auto accounts = key.getAccounts(coin);
    EXPECT_EQ(accounts.size(), 1ul);
    return accounts.front();
}

// Each account, including one on a custom path, is selected by its address and gets its own key.
TEST(StoredKeySigning, SelectsAccountByAddress) {
    auto key = StoredKey::createWithMnemonicAddDefaultAddress("name", gPassword, gMnemonic, TWCoinTypeEthereum);
    const auto defaultAccount = onlyAccount(key, TWCoinTypeEthereum);
    const auto wallet = key.wallet(gPassword);
    const auto customPath = DerivationPath("m/44'/60'/1'/0/0");
    const auto customKey = wallet.getKey(TWCoinTypeEthereum, customPath);
    const auto customAddress = TW::deriveAddress(TWCoinTypeEthereum, customKey);
    key.addAccount(customAddress, TWCoinTypeEthereum, TWDerivationDefault, customPath, "", "");

    const auto custom = withStoredKey(key, TWCoinTypeEthereum, customAddress, gPassword, returnKey);
    ASSERT_TRUE(custom.ok()) << custom.message;
    EXPECT_EQ(hex(custom.data), hex(customKey.bytes));
    const auto byDefault = withStoredKey(key, TWCoinTypeEthereum, defaultAccount.address, gPassword, returnKey);
    ASSERT_TRUE(byDefault.ok()) << byDefault.message;
    EXPECT_EQ(hex(byDefault.data), hex(wallet.getKey(TWCoinTypeEthereum, defaultAccount.derivationPath).bytes));
    EXPECT_EQ(key.accounts.size(), 2ul);
}

TEST(StoredKeySigning, PrivateKeyStoredKey) {
    const auto key = StoredKey::createWithPrivateKeyAddDefaultAddress("name", gPassword, TWCoinTypeTron, gRawKey);
    const auto result = withStoredKey(key, TWCoinTypeTron, onlyAccount(key, TWCoinTypeTron).address, gPassword, returnKey);
    ASSERT_TRUE(result.ok()) << result.message;
    EXPECT_EQ(hex(result.data), hex(gRawKey));
}

// No account for (coin, address): reported before decryption (a wrong password is never reached), and
// no account is added as a side effect.
TEST(StoredKeySigning, AccountNotFound) {
    auto key = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelDefault);
    const auto address = key.wallet(gPassword).deriveAddress(TWCoinTypeEthereum);
    EXPECT_EQ(withStoredKey(key, TWCoinTypeEthereum, address, gWrongPassword, returnKey).error, TWStoredKeyErrorAccountNotFound);
    EXPECT_EQ(key.accounts.size(), 0ul);

    // A private key imported for another coin has no account for this one.
    const auto bitcoinKey = StoredKey::createWithPrivateKeyAddDefaultAddress("name", gPassword, TWCoinTypeBitcoin, gRawKey);
    const auto ethereumAddress = TW::deriveAddress(TWCoinTypeEthereum, PrivateKey(gRawKey));
    EXPECT_EQ(withStoredKey(bitcoinKey, TWCoinTypeEthereum, ethereumAddress, gPassword, returnKey).error, TWStoredKeyErrorAccountNotFound);
}

// An account whose path does not reproduce its address, or one address under two paths (a keystore
// loaded from JSON can carry such records), is not trusted.
TEST(StoredKeySigning, AccountMismatch) {
    auto key = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelDefault);
    const auto otherAddress = "0x0000000000000000000000000000000000000001";
    key.addAccount(otherAddress, TWCoinTypeEthereum, TWDerivationDefault, DerivationPath("m/44'/60'/0'/0/0"), "", "");
    EXPECT_EQ(withStoredKey(key, TWCoinTypeEthereum, otherAddress, gPassword, returnKey).error, TWStoredKeyErrorAccountMismatch);

    auto ambiguous = StoredKey::createWithMnemonicAddDefaultAddress("name", gPassword, gMnemonic, TWCoinTypeEthereum);
    const auto account = onlyAccount(ambiguous, TWCoinTypeEthereum);
    ambiguous.accounts.emplace_back(account.address, TWCoinTypeEthereum, TWDerivationDefault, DerivationPath("m/44'/60'/1'/0/0"), "", "");
    EXPECT_EQ(withStoredKey(ambiguous, TWCoinTypeEthereum, account.address, gPassword, returnKey).error, TWStoredKeyErrorAccountMismatch);
}

// A wrong password fails the MAC check; a payload that passes it but holds no valid mnemonic or key is
// a decryption failure.
TEST(StoredKeySigning, DecryptionErrors) {
    const auto cipher = AESParameters::AESParametersFromEncryption(TWStoredKeyEncryptionAes128Ctr);
    auto mnemonicKey = StoredKey::createWithMnemonicAddDefaultAddress("name", gPassword, gMnemonic, TWCoinTypeEthereum);
    const auto account = onlyAccount(mnemonicKey, TWCoinTypeEthereum);
    EXPECT_EQ(withStoredKey(mnemonicKey, TWCoinTypeEthereum, account.address, gWrongPassword, returnKey).error, TWStoredKeyErrorWrongPassword);
    mnemonicKey.payload = EncryptedPayload(gPassword, TW::data(std::string("not a valid mnemonic")), cipher, ScryptParameters::minimal());
    EXPECT_EQ(withStoredKey(mnemonicKey, TWCoinTypeEthereum, account.address, gPassword, returnKey).error, TWStoredKeyErrorDecryptionFailed);

    auto rawKey = StoredKey::createWithPrivateKeyAddDefaultAddress("name", gPassword, TWCoinTypeEthereum, gRawKey);
    rawKey.payload = EncryptedPayload(gPassword, Data(32, 0), cipher, ScryptParameters::minimal()); // zero key: invalid
    EXPECT_EQ(withStoredKey(rawKey, TWCoinTypeEthereum, onlyAccount(rawKey, TWCoinTypeEthereum).address, gPassword, returnKey).error, TWStoredKeyErrorDecryptionFailed);
}

// An exception nothing mapped to its own error is `internal`; nothing escapes.
TEST(StoredKeySigning, UnexpectedExceptionIsInternal) {
    const auto key = StoredKey::createWithPrivateKeyAddDefaultAddress("name", gPassword, TWCoinTypeEthereum, gRawKey);
    const auto result = withStoredKey(key, TWCoinTypeEthereum, onlyAccount(key, TWCoinTypeEthereum).address, gPassword,
                                      [](const PrivateKey&) -> StoredKeyResult { throw std::runtime_error("bug"); });
    EXPECT_EQ(result.error, TWStoredKeyErrorInternal);
    EXPECT_TRUE(result.data.empty());
}

// Every failure carries a fixed, non-empty description that never echoes the input or the address.
TEST(StoredKeySigning, ErrorMessagesAreFixedText) {
    const auto key = StoredKey::createWithMnemonicAddDefaultAddress("name", gPassword, gMnemonic, TWCoinTypeEthereum);
    const auto address = onlyAccount(key, TWCoinTypeEthereum).address;
    for (const auto& failure : {withStoredKey(key, TWCoinTypeEthereum, "0x0000000000000000000000000000000000000001", gPassword, returnKey),
                                withStoredKey(key, TWCoinTypeEthereum, address, gWrongPassword, returnKey)}) {
        EXPECT_NE(failure.error, TWStoredKeyErrorOk);
        const std::string message = failure.message;
        EXPECT_FALSE(message.empty());
        EXPECT_EQ(message.find("0x"), std::string::npos) << message;
        EXPECT_EQ(message.find(address), std::string::npos) << message;
    }
}

// A coin whose signer cannot take a key this way is refused before the account lookup.
TEST(StoredKeySigning, AnySignerUnsupportedCoin) {
    const StoredKeyAccount account("4646464646464646464646464646464646464646464646464646464646464646", TWCoinTypeCosmos);
    const auto input = DATA("0a00");
    EXPECT_EQ(storedKeyResultError(TWAnySignerSignWithStoredKey(input.get(), TWCoinTypeCosmos, account.key.get(), account.address.get(), account.password.get())), TWStoredKeyErrorUnsupportedCoin);
}

} // namespace TW::Keystore::signing_tests
