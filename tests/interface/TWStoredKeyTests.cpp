// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include "TestUtilities.h"

#include <TrustWalletCore/TWAccount.h>
#include <TrustWalletCore/TWCoinType.h>
#include <TrustWalletCore/TWPrivateKey.h>
#include <TrustWalletCore/TWStoredKey.h>
#include <TrustWalletCore/TWData.h>
#include "../src/HexCoding.h"

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>

#ifdef _WIN32
#include <windows.h>
#endif

extern std::string TESTS_ROOT;

using namespace TW;
using namespace std;


/// Return a StoredKey instance that can be used for further tests.  Needs to be deleted at the end.
struct std::shared_ptr<TWStoredKey> createAStoredKey(TWCoinType coin, TWData* password, TWStoredKeyEncryption encryption = TWStoredKeyEncryptionAes128Ctr) {
    const auto mnemonic = WRAPS(TWStringCreateWithUTF8Bytes("team engine square letter hero song dizzy scrub tornado fabric divert saddle"));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportHDWalletWithEncryption(mnemonic.get(), name.get(), password, coin, encryption));
    return key;
}

/// Return a StoredKey instance that can be used for further tests.  Needs to be deleted at the end.
struct std::shared_ptr<TWStoredKey> createDefaultStoredKey(TWStoredKeyEncryption encryption = TWStoredKeyEncryptionAes128Ctr) {
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));

    return createAStoredKey(TWCoinTypeBitcoin, password.get(), encryption);
}

/// Reads the entire contents of the file at `path` into a Data buffer.
/// Throws std::invalid_argument if the file cannot be opened.
/// Note: uses a byte-by-byte loop instead of ifs.read() to avoid static-analysis warnings.
static Data readFileData(const string& path) {
    ifstream ifs(std::filesystem::u8path(path));
    if (!ifs.is_open()) throw std::invalid_argument("Cannot open file: " + path);
    ifs.seekg(0, ifs.end);
    const auto length = ifs.tellg();
    ifs.seekg(0, ifs.beg);
    Data data(length);
    size_t idx = 0;
    while (!ifs.eof() && idx < static_cast<size_t>(length)) { char c = ifs.get(); data[idx++] = static_cast<uint8_t>(c); }
    return data;
}

TEST(TWStoredKey, loadPBKDF2Key) {
    const auto filename = WRAPS(TWStringCreateWithUTF8Bytes((TESTS_ROOT + "/common/Keystore/Data/pbkdf2.json").c_str()));
    const auto key = WRAP(TWStoredKey, TWStoredKeyLoad(filename.get()));
    const auto keyId = WRAPS(TWStoredKeyIdentifier(key.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(keyId.get())), "3198bc9c-6672-5ab3-d995-4942343ae5b6");
}

TEST(TWStoredKey, loadNonexistent) {
    const auto filenameInvalid = WRAPS(TWStringCreateWithUTF8Bytes((TESTS_ROOT + "_NO_/_SUCH_/_FILE_").c_str()));
    const auto nokey = WRAP(TWStoredKey, TWStoredKeyLoad(filenameInvalid.get()));
    EXPECT_EQ(nokey.get(), nullptr);
}

TEST(TWStoredKey, decryptLegacyMnemonicDropsTrailingNul) {
    const auto filename = WRAPS(TWStringCreateWithUTF8Bytes((TESTS_ROOT + "/common/Keystore/Data/legacy-mnemonic.json").c_str()));
    const auto key = WRAP(TWStoredKey, TWStoredKeyLoad(filename.get()));
    ASSERT_NE(key, nullptr);
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t*>("password"), 8));
    const auto mnemonic = WRAPS(TWStoredKeyDecryptMnemonic(key.get(), password.get()));
    ASSERT_NE(mnemonic, nullptr);
    EXPECT_EQ(string(TWStringUTF8Bytes(mnemonic.get()), TWStringSize(mnemonic.get())),
              "ripple scissors kick mammal hire column oak again sun offer wealth tomorrow wagon turn back");
}

TEST(TWStoredKey, createWallet) {
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto key = WRAP(TWStoredKey, TWStoredKeyCreateLevelAndEncryption(name.get(), password.get(), TWStoredKeyEncryptionLevelDefault, TWStoredKeyEncryptionAes128Ctr));
    const auto name2 = WRAPS(TWStoredKeyName(key.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(name2.get())), "name");
    const auto mnemonic = WRAPS(TWStoredKeyDecryptMnemonic(key.get(), password.get()));
    // mnemonic is random, check that it's reasonably long
    EXPECT_TRUE(TWStringSize(mnemonic.get()) > 36);
}

TEST(TWStoredKey, importPrivateKey) {
    const auto privateKeyHex = "3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266";
    const auto privateKey = WRAPD(TWDataCreateWithHexString(WRAPS(TWStringCreateWithUTF8Bytes(privateKeyHex)).get()));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeBitcoin;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportPrivateKey(privateKey.get(), name.get(), password.get(), coin));
    const auto privateKey2 = WRAPD(TWStoredKeyDecryptPrivateKey(key.get(), password.get()));
    EXPECT_EQ(hex(data(TWDataBytes(privateKey2.get()), TWDataSize(privateKey2.get()))), privateKeyHex);
    
    const auto privateKey3 = TWStoredKeyPrivateKey(key.get(), coin, password.get());
    const auto pkData3 = WRAPD(TWPrivateKeyData(privateKey3));
    EXPECT_EQ(hex(data(TWDataBytes(pkData3.get()), TWDataSize(pkData3.get()))), privateKeyHex);
    TWPrivateKeyDelete(privateKey3);
}

TEST(TWStoredKey, importPrivateKeyAes192Ctr) {
    const auto privateKeyHex = "3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266";
    const auto privateKey = WRAPD(TWDataCreateWithHexString(WRAPS(TWStringCreateWithUTF8Bytes(privateKeyHex)).get()));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeBitcoin;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportPrivateKeyWithEncryption(privateKey.get(), name.get(), password.get(), coin, TWStoredKeyEncryptionAes192Ctr));
    const auto privateKey2 = WRAPD(TWStoredKeyDecryptPrivateKey(key.get(), password.get()));
    EXPECT_EQ(hex(data(TWDataBytes(privateKey2.get()), TWDataSize(privateKey2.get()))), privateKeyHex);

    const auto privateKey3 = TWStoredKeyPrivateKey(key.get(), coin, password.get());
    const auto pkData3 = WRAPD(TWPrivateKeyData(privateKey3));
    EXPECT_EQ(hex(data(TWDataBytes(pkData3.get()), TWDataSize(pkData3.get()))), privateKeyHex);
    TWPrivateKeyDelete(privateKey3);
}

TEST(TWStoredKey, importPrivateKeyAes256Ctr) {
    const auto privateKeyHex = "3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266";
    const auto privateKey = WRAPD(TWDataCreateWithHexString(WRAPS(TWStringCreateWithUTF8Bytes(privateKeyHex)).get()));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeBitcoin;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportPrivateKeyWithEncryption(privateKey.get(), name.get(), password.get(), coin, TWStoredKeyEncryptionAes256Ctr));
    const auto privateKey2 = WRAPD(TWStoredKeyDecryptPrivateKey(key.get(), password.get()));
    EXPECT_EQ(hex(data(TWDataBytes(privateKey2.get()), TWDataSize(privateKey2.get()))), privateKeyHex);

    const auto privateKey3 = TWStoredKeyPrivateKey(key.get(), coin, password.get());
    const auto pkData3 = WRAPD(TWPrivateKeyData(privateKey3));
    EXPECT_EQ(hex(data(TWDataBytes(pkData3.get()), TWDataSize(pkData3.get()))), privateKeyHex);
    TWPrivateKeyDelete(privateKey3);
}

TEST(TWStoredKey, importPrivateKeyAes256Legacy) {
    const auto privateKeyHex = "28071bf4e2b0340db41b807ed8a5514139e5d6427ff9d58dbd22b7ed187103a4";
    const auto privateKey = WRAPD(TWDataCreateWithHexString(WRAPS(TWStringCreateWithUTF8Bytes(privateKeyHex)).get()));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeBitcoin;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportPrivateKeyWithEncryptionAndDerivation(privateKey.get(), name.get(), password.get(), coin, TWStoredKeyEncryptionAes256Ctr, TWDerivationBitcoinLegacy));
    const auto privateKey2 = WRAPD(TWStoredKeyDecryptPrivateKey(key.get(), password.get()));
    EXPECT_EQ(hex(data(TWDataBytes(privateKey2.get()), TWDataSize(privateKey2.get()))), privateKeyHex);

    const auto privateKey3 = TWStoredKeyPrivateKey(key.get(), coin, password.get());
    const auto pkData3 = WRAPD(TWPrivateKeyData(privateKey3));
    EXPECT_EQ(hex(data(TWDataBytes(pkData3.get()), TWDataSize(pkData3.get()))), privateKeyHex);
    TWPrivateKeyDelete(privateKey3);

    const auto accountCoin = WRAP(TWAccount, TWStoredKeyAccount(key.get(),0));
    const auto accountAddress = WRAPS(TWAccountAddress(accountCoin.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(accountAddress.get())), "1PeUvjuxyf31aJKX6kCXuaqxhmG78ZUdL1");
}

TEST(TWStoredKey, importPrivateKeyAes256Taproot) {
    const auto privateKeyHex = "28071bf4e2b0340db41b807ed8a5514139e5d6427ff9d58dbd22b7ed187103a4";
    const auto privateKey = WRAPD(TWDataCreateWithHexString(WRAPS(TWStringCreateWithUTF8Bytes(privateKeyHex)).get()));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeBitcoin;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportPrivateKeyWithEncryptionAndDerivation(privateKey.get(), name.get(), password.get(), coin, TWStoredKeyEncryptionAes256Ctr, TWDerivationBitcoinSegwit));
    const auto privateKey2 = WRAPD(TWStoredKeyDecryptPrivateKey(key.get(), password.get()));
    EXPECT_EQ(hex(data(TWDataBytes(privateKey2.get()), TWDataSize(privateKey2.get()))), privateKeyHex);

    const auto privateKey3 = TWStoredKeyPrivateKey(key.get(), coin, password.get());
    const auto pkData3 = WRAPD(TWPrivateKeyData(privateKey3));
    EXPECT_EQ(hex(data(TWDataBytes(pkData3.get()), TWDataSize(pkData3.get()))), privateKeyHex);
    TWPrivateKeyDelete(privateKey3);

    const auto accountCoin = WRAP(TWAccount, TWStoredKeyAccount(key.get(),0));
    const auto accountAddress = WRAPS(TWAccountAddress(accountCoin.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(accountAddress.get())), "bc1qlp5hssx3qstf3m0mt7fd6tzlh90ssm32u2llf4");
}

TEST(TWStoredKey, importPrivateKeyHexButDecryptEncoded) {
    const auto privateKeyHex = "3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266";
    const auto privateKey = WRAPD(TWDataCreateWithHexString(WRAPS(TWStringCreateWithUTF8Bytes(privateKeyHex)).get()));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeBitcoin;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportPrivateKey(privateKey.get(), name.get(), password.get(), coin));
    const auto privateKey2 = WRAPD(TWStoredKeyDecryptPrivateKey(key.get(), password.get()));
    EXPECT_EQ(hex(data(TWDataBytes(privateKey2.get()), TWDataSize(privateKey2.get()))), privateKeyHex);
    EXPECT_FALSE(TWStoredKeyHasPrivateKeyEncoded(key.get()));
    const auto privateKey2Encoded = WRAPS(TWStoredKeyDecryptPrivateKeyEncoded(key.get(), password.get()));
    EXPECT_EQ(std::string(TWStringUTF8Bytes(privateKey2Encoded.get())), privateKeyHex);
    
    const auto privateKey3 = TWStoredKeyPrivateKey(key.get(), coin, password.get());
    const auto pkData3 = WRAPD(TWPrivateKeyData(privateKey3));
    EXPECT_EQ(hex(data(TWDataBytes(pkData3.get()), TWDataSize(pkData3.get()))), privateKeyHex);
    TWPrivateKeyDelete(privateKey3);
}

TEST(TWStoredKey, importPrivateKeyEncodedHex) {
    const auto privateKeyHex = "3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266";
    const auto privateKey = WRAPS(TWStringCreateWithUTF8Bytes(privateKeyHex));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeBitcoin;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportPrivateKeyEncoded(privateKey.get(), name.get(), password.get(), coin));
    const auto privateKey2 = WRAPD(TWStoredKeyDecryptPrivateKey(key.get(), password.get()));
    EXPECT_EQ(hex(data(TWDataBytes(privateKey2.get()), TWDataSize(privateKey2.get()))), privateKeyHex);
    EXPECT_TRUE(TWStoredKeyHasPrivateKeyEncoded(key.get()));
    const auto privateKey2Encoded = WRAPS(TWStoredKeyDecryptPrivateKeyEncoded(key.get(), password.get()));
    EXPECT_EQ(std::string(TWStringUTF8Bytes(privateKey2Encoded.get())), privateKeyHex);
    
    const auto privateKey3 = TWStoredKeyPrivateKey(key.get(), coin, password.get());
    const auto pkData3 = WRAPD(TWPrivateKeyData(privateKey3));
    EXPECT_EQ(hex(data(TWDataBytes(pkData3.get()), TWDataSize(pkData3.get()))), privateKeyHex);
    TWPrivateKeyDelete(privateKey3);
}

TEST(TWStoredKey, importPrivateKeyEncodedHexLegacy) {
    const auto privateKeyHex = "28071bf4e2b0340db41b807ed8a5514139e5d6427ff9d58dbd22b7ed187103a4";
    const auto privateKey = WRAPS(TWStringCreateWithUTF8Bytes(privateKeyHex));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeBitcoin;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportPrivateKeyEncodedWithEncryptionAndDerivation(privateKey.get(), name.get(), password.get(), coin, TWStoredKeyEncryptionAes128Ctr, TWDerivationBitcoinLegacy));
    const auto privateKey2 = WRAPD(TWStoredKeyDecryptPrivateKey(key.get(), password.get()));
    EXPECT_EQ(hex(data(TWDataBytes(privateKey2.get()), TWDataSize(privateKey2.get()))), privateKeyHex);
    EXPECT_TRUE(TWStoredKeyHasPrivateKeyEncoded(key.get()));
    const auto privateKey2Encoded = WRAPS(TWStoredKeyDecryptPrivateKeyEncoded(key.get(), password.get()));
    EXPECT_EQ(std::string(TWStringUTF8Bytes(privateKey2Encoded.get())), privateKeyHex);

    const auto privateKey3 = TWStoredKeyPrivateKey(key.get(), coin, password.get());
    const auto pkData3 = WRAPD(TWPrivateKeyData(privateKey3));
    EXPECT_EQ(hex(data(TWDataBytes(pkData3.get()), TWDataSize(pkData3.get()))), privateKeyHex);
    TWPrivateKeyDelete(privateKey3);

    const auto accountCoin = WRAP(TWAccount, TWStoredKeyAccount(key.get(),0));
    const auto accountAddress = WRAPS(TWAccountAddress(accountCoin.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(accountAddress.get())), "1PeUvjuxyf31aJKX6kCXuaqxhmG78ZUdL1");
}

TEST(TWStoredKey, importPrivateKeyEncodedStellar) {
    const auto privateKeyEncoded = "SAV76USXIJOBMEQXPANUOQM6F5LIOTLPDIDVRJBFFE2MDJXG24TAPUU7";
    const auto decodedPrivateKeyHex = "2bff5257425c161217781b47419e2f56874d6f1a0758a4252934c1a6e6d72607";
    const auto privateKey = WRAPS(TWStringCreateWithUTF8Bytes(privateKeyEncoded));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeStellar;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportPrivateKeyEncoded(privateKey.get(), name.get(), password.get(), coin));
    const auto privateKey2 = WRAPD(TWStoredKeyDecryptPrivateKey(key.get(), password.get()));
    EXPECT_EQ(hex(data(TWDataBytes(privateKey2.get()), TWDataSize(privateKey2.get()))), decodedPrivateKeyHex);
    EXPECT_TRUE(TWStoredKeyHasPrivateKeyEncoded(key.get()));
    const auto privateKey2Encoded = WRAPS(TWStoredKeyDecryptPrivateKeyEncoded(key.get(), password.get()));
    EXPECT_EQ(std::string(TWStringUTF8Bytes(privateKey2Encoded.get())), privateKeyEncoded);
    
    const auto privateKey3 = TWStoredKeyPrivateKey(key.get(), coin, password.get());
    const auto pkData3 = WRAPD(TWPrivateKeyData(privateKey3));
    EXPECT_EQ(hex(data(TWDataBytes(pkData3.get()), TWDataSize(pkData3.get()))), decodedPrivateKeyHex);
    TWPrivateKeyDelete(privateKey3);
}

TEST(TWStoredKey, importPrivateKeyEncodedSolana) {
    const auto solanaPrivateKey = "A7psj2GW7ZMdY4E5hJq14KMeYg7HFjULSsWSrTXZLvYr";
    const auto decodedSolanaPrivateKeyHex = "8778cc93c6596387e751d2dc693bbd93e434bd233bc5b68a826c56131821cb63";
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto solanaKey = WRAP(TWStoredKey, TWStoredKeyImportPrivateKeyEncoded(WRAPS(TWStringCreateWithUTF8Bytes(solanaPrivateKey)).get(), name.get(), password.get(), TWCoinTypeSolana));
    const auto solanaPrivateKey2 = WRAPD(TWStoredKeyDecryptPrivateKey(solanaKey.get(), password.get()));
    EXPECT_EQ(hex(data(TWDataBytes(solanaPrivateKey2.get()), TWDataSize(solanaPrivateKey2.get()))), decodedSolanaPrivateKeyHex);
    EXPECT_TRUE(TWStoredKeyHasPrivateKeyEncoded(solanaKey.get()));
    const auto solanaPrivateKey2Encoded = WRAPS(TWStoredKeyDecryptPrivateKeyEncoded(solanaKey.get(), password.get()));
    EXPECT_EQ(std::string(TWStringUTF8Bytes(solanaPrivateKey2Encoded.get())), solanaPrivateKey);
    
    const auto solanaPrivateKey3 = TWStoredKeyPrivateKey(solanaKey.get(), TWCoinTypeSolana, password.get());
    const auto solanaPkData3 = WRAPD(TWPrivateKeyData(solanaPrivateKey3));
    EXPECT_EQ(hex(data(TWDataBytes(solanaPkData3.get()), TWDataSize(solanaPkData3.get()))), decodedSolanaPrivateKeyHex);
    TWPrivateKeyDelete(solanaPrivateKey3);
}

TEST(TWStoredKey, importPrivateKeyHexEncodedSolana) {
    const auto solanaPrivateKey = "8778cc93c6596387e751d2dc693bbd93e434bd233bc5b68a826c56131821cb63";
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto solanaKey = WRAP(TWStoredKey, TWStoredKeyImportPrivateKeyEncoded(WRAPS(TWStringCreateWithUTF8Bytes(solanaPrivateKey)).get(), name.get(), password.get(), TWCoinTypeSolana));
    const auto solanaPrivateKey2 = WRAPD(TWStoredKeyDecryptPrivateKey(solanaKey.get(), password.get()));
    EXPECT_EQ(hex(data(TWDataBytes(solanaPrivateKey2.get()), TWDataSize(solanaPrivateKey2.get()))), solanaPrivateKey);
    EXPECT_TRUE(TWStoredKeyHasPrivateKeyEncoded(solanaKey.get()));
    const auto solanaPrivateKey2Encoded = WRAPS(TWStoredKeyDecryptPrivateKeyEncoded(solanaKey.get(), password.get()));
    EXPECT_EQ(std::string(TWStringUTF8Bytes(solanaPrivateKey2Encoded.get())), solanaPrivateKey);

    const auto solanaPrivateKey3 = TWStoredKeyPrivateKey(solanaKey.get(), TWCoinTypeSolana, password.get());
    const auto solanaPkData3 = WRAPD(TWPrivateKeyData(solanaPrivateKey3));
    EXPECT_EQ(hex(data(TWDataBytes(solanaPkData3.get()), TWDataSize(solanaPkData3.get()))), solanaPrivateKey);
    TWPrivateKeyDelete(solanaPrivateKey3);
}

TEST(TWStoredKey, importPrivateKeyEncodedAes256) {
    const auto privateKeyEncoded = "SAV76USXIJOBMEQXPANUOQM6F5LIOTLPDIDVRJBFFE2MDJXG24TAPUU7";
    const auto decodedPrivateKeyHex = "2bff5257425c161217781b47419e2f56874d6f1a0758a4252934c1a6e6d72607";
    const auto privateKey = WRAPS(TWStringCreateWithUTF8Bytes(privateKeyEncoded));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeStellar;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportPrivateKeyEncodedWithEncryption(privateKey.get(), name.get(), password.get(), coin, TWStoredKeyEncryptionAes256Ctr));
    const auto privateKey2 = WRAPD(TWStoredKeyDecryptPrivateKey(key.get(), password.get()));
    EXPECT_EQ(hex(data(TWDataBytes(privateKey2.get()), TWDataSize(privateKey2.get()))), decodedPrivateKeyHex);

    const auto privateKey3 = TWStoredKeyPrivateKey(key.get(), coin, password.get());
    const auto pkData3 = WRAPD(TWPrivateKeyData(privateKey3));
    EXPECT_EQ(hex(data(TWDataBytes(pkData3.get()), TWDataSize(pkData3.get()))), decodedPrivateKeyHex);
    TWPrivateKeyDelete(privateKey3);
}

TEST(TWStoredKey, importHDWallet) {
    const auto mnemonic = WRAPS(TWStringCreateWithUTF8Bytes("team engine square letter hero song dizzy scrub tornado fabric divert saddle"));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeBitcoin;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportHDWallet(mnemonic.get(), name.get(), password.get(), coin));
    EXPECT_TRUE(TWStoredKeyIsMnemonic(key.get()));

    // invalid mnemonic
    const auto mnemonicInvalid = WRAPS(TWStringCreateWithUTF8Bytes("_THIS_IS_AN_INVALID_MNEMONIC_"));
    const auto nokey = WRAP(TWStoredKey, TWStoredKeyImportHDWallet(mnemonicInvalid.get(), name.get(), password.get(), coin));
    EXPECT_EQ(nokey.get(), nullptr);
}

TEST(TWStoredKey, importHDWalletAES192Ctr) {
    const auto mnemonic = WRAPS(TWStringCreateWithUTF8Bytes("team engine square letter hero song dizzy scrub tornado fabric divert saddle"));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeBitcoin;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportHDWalletWithEncryption(mnemonic.get(), name.get(), password.get(), coin, TWStoredKeyEncryptionAes192Ctr));
    EXPECT_TRUE(TWStoredKeyIsMnemonic(key.get()));

    // invalid mnemonic
    const auto mnemonicInvalid = WRAPS(TWStringCreateWithUTF8Bytes("_THIS_IS_AN_INVALID_MNEMONIC_"));
    const auto nokey = WRAP(TWStoredKey, TWStoredKeyImportHDWalletWithEncryption(mnemonicInvalid.get(), name.get(), password.get(), coin, TWStoredKeyEncryptionAes192Ctr));
    EXPECT_EQ(nokey.get(), nullptr);
}

TEST(TWStoredKey, importHDWalletAES256Ctr) {
    const auto mnemonic = WRAPS(TWStringCreateWithUTF8Bytes("team engine square letter hero song dizzy scrub tornado fabric divert saddle"));
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto coin = TWCoinTypeBitcoin;
    const auto key = WRAP(TWStoredKey, TWStoredKeyImportHDWalletWithEncryption(mnemonic.get(), name.get(), password.get(), coin, TWStoredKeyEncryptionAes256Ctr));
    EXPECT_TRUE(TWStoredKeyIsMnemonic(key.get()));

    // invalid mnemonic
    const auto mnemonicInvalid = WRAPS(TWStringCreateWithUTF8Bytes("_THIS_IS_AN_INVALID_MNEMONIC_"));
    const auto nokey = WRAP(TWStoredKey, TWStoredKeyImportHDWalletWithEncryption(mnemonicInvalid.get(), name.get(), password.get(), coin, TWStoredKeyEncryptionAes256Ctr));
    EXPECT_EQ(nokey.get(), nullptr);
}

TEST(TWStoredKey, addressAddRemove) {
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));

    const auto coin = TWCoinTypeBitcoin;
    const auto key = createAStoredKey(coin, password.get());

    const auto wallet = WRAP(TWHDWallet, TWStoredKeyWallet(key.get(), password.get()));
    const auto accountCoin = WRAP(TWAccount, TWStoredKeyAccountForCoin(key.get(), coin, wallet.get()));
    const auto accountAddress = WRAPS(TWAccountAddress(accountCoin.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(accountAddress.get())), "bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny");

    EXPECT_EQ(TWStoredKeyAccountCount(key.get()), 1ul);
    const auto accountIdx = WRAP(TWAccount, TWStoredKeyAccount(key.get(), 0));

    TWStoredKeyRemoveAccountForCoin(key.get(), coin);
    EXPECT_EQ(TWStoredKeyAccountCount(key.get()), 0ul);

    const auto addressAdd = "bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny";
    const auto derivationPath = "m/84'/0'/0'/0/0";
    const auto extPubKeyAdd = "zpub6qbsWdbcKW9sC6shTKK4VEhfWvDCoWpfLnnVfYKHLHt31wKYUwH3aFDz4WLjZvjHZ5W4qVEyk37cRwzTbfrrT1Gnu8SgXawASnkdQ994atn";
    const auto pubKey = "02df6fc590ab3101bbe0bb5765cbaeab9b5dcfe09ac9315d707047cbd13bc7e006";

    TWStoredKeyAddAccount(key.get(),
        WRAPS(TWStringCreateWithUTF8Bytes(addressAdd)).get(),
        TWCoinTypeBitcoin,
        WRAPS(TWStringCreateWithUTF8Bytes(derivationPath)).get(),
        WRAPS(TWStringCreateWithUTF8Bytes(pubKey)).get(),
        WRAPS(TWStringCreateWithUTF8Bytes(extPubKeyAdd)).get());
    EXPECT_EQ(TWStoredKeyAccountCount(key.get()), 1ul);

    // invalid account index
    EXPECT_EQ(TWStoredKeyAccount(key.get(), 1001), nullptr);
}

TEST(TWStoredKey, addressAddRemoveDerivationPath) {
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));

    const auto coin = TWCoinTypeBitcoin;
    const auto key = createAStoredKey(coin, password.get());

    const auto wallet = WRAP(TWHDWallet, TWStoredKeyWallet(key.get(), password.get()));
    const auto accountCoin = WRAP(TWAccount, TWStoredKeyAccountForCoin(key.get(), coin, wallet.get()));
    const auto accountAddress = WRAPS(TWAccountAddress(accountCoin.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(accountAddress.get())), "bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny");

    EXPECT_EQ(TWStoredKeyAccountCount(key.get()), 1ul);
    const auto accountIdx = WRAP(TWAccount, TWStoredKeyAccount(key.get(), 0));

    const auto derivationPath0 = "m/84'/0'/0'/0/0";
    const auto derivationPath1 = "m/84'/0'/0'/1/0";

    TWStoredKeyRemoveAccountForCoinDerivationPath(key.get(), coin, WRAPS(TWStringCreateWithUTF8Bytes(derivationPath1)).get());
    EXPECT_EQ(TWStoredKeyAccountCount(key.get()), 1ul);

    TWStoredKeyRemoveAccountForCoinDerivationPath(key.get(), coin, WRAPS(TWStringCreateWithUTF8Bytes(derivationPath0)).get());
    EXPECT_EQ(TWStoredKeyAccountCount(key.get()), 0ul);
}

TEST(TWStoredKey, addressAddDerivation) {
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));

    const auto coin = TWCoinTypeBitcoin;
    const auto key = createAStoredKey(coin, password.get());
    const auto wallet = WRAP(TWHDWallet, TWStoredKeyWallet(key.get(), password.get()));

    const auto accountCoin1 = WRAP(TWAccount, TWStoredKeyAccountForCoinDerivation(key.get(), coin, TWDerivationDefault, wallet.get()));
    const auto accountAddress1 = WRAPS(TWAccountAddress(accountCoin1.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(accountAddress1.get())), "bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny");

    const auto accountCoin2 = WRAP(TWAccount, TWStoredKeyAccountForCoinDerivation(key.get(), coin, TWDerivationBitcoinLegacy, wallet.get()));
    const auto accountAddress2 = WRAPS(TWAccountAddress(accountCoin2.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(accountAddress2.get())), "1NyRyFewhZcWMa9XCj3bBxSXPXyoSg8dKz");

    EXPECT_EQ(TWStoredKeyAccountCount(key.get()), 2ul);

    const auto accountCoin3 = WRAP(TWAccount, TWStoredKeyAccountForCoinDerivation(key.get(), coin, TWDerivationBitcoinTaproot, wallet.get()));
    const auto accountAddress3 = WRAPS(TWAccountAddress(accountCoin3.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(accountAddress3.get())), "bc1pyqkqf20fmmwmcxf98tv6k63e2sgnjy4zne6d0r32vxwm3au0hnksq6ec57");
}

TEST(TWStoredKey, exportJSON) {
    const auto key = createDefaultStoredKey();
    const auto json = WRAPD(TWStoredKeyExportJSON(key.get()));
    // check size and first character
    EXPECT_TRUE(TWDataSize(json.get()) > 100);
    const auto jsonBytes = TWDataBytes(json.get());
    EXPECT_EQ(jsonBytes[0], '{');
}

TEST(TWStoredKey, storeAndImportJSONAES192Ctr) {
    const auto key = createDefaultStoredKey(TWStoredKeyEncryptionAes192Ctr);
    const auto outFileName = string(getTestTempDir() + "/TWStoredKey_store.json");
    const auto outFileNameStr = WRAPS(TWStringCreateWithUTF8Bytes(outFileName.c_str()));
    EXPECT_TRUE(TWStoredKeyStore(key.get(), outFileNameStr.get()));

    auto json = readFileData(outFileName);
    EXPECT_GT(json.size(), 20ul);
    const auto key2 = WRAP(TWStoredKey, TWStoredKeyImportJSON(WRAPD(TWDataCreateWithData(&json)).get()));
    const auto name2 = WRAPS(TWStoredKeyName(key2.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(name2.get())), "name");
}

TEST(TWStoredKey, storeAndImportJSONAES256Ctr) {
    const auto key = createDefaultStoredKey(TWStoredKeyEncryptionAes256Ctr);
    const auto outFileName = string(getTestTempDir() + "/TWStoredKey_store.json");
    const auto outFileNameStr = WRAPS(TWStringCreateWithUTF8Bytes(outFileName.c_str()));
    EXPECT_TRUE(TWStoredKeyStore(key.get(), outFileNameStr.get()));

    auto json = readFileData(outFileName);
    EXPECT_GT(json.size(), 20ul);
    const auto key2 = WRAP(TWStoredKey, TWStoredKeyImportJSON(WRAPD(TWDataCreateWithData(&json)).get()));
    const auto name2 = WRAPS(TWStoredKeyName(key2.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(name2.get())), "name");
}

TEST(TWStoredKey, storeAndImportJSON) {
    const auto key = createDefaultStoredKey();
    const auto outFileName = string(getTestTempDir() + "/TWStoredKey_store.json");
    const auto outFileNameStr = WRAPS(TWStringCreateWithUTF8Bytes(outFileName.c_str()));
    EXPECT_TRUE(TWStoredKeyStore(key.get(), outFileNameStr.get()));

    auto json = readFileData(outFileName);
    EXPECT_GT(json.size(), 20ul);
    const auto key2 = WRAP(TWStoredKey, TWStoredKeyImportJSON(WRAPD(TWDataCreateWithData(&json)).get()));
    const auto name2 = WRAPS(TWStoredKeyName(key2.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(name2.get())), "name");
}

TEST(TWStoredKey, importJsonInvalid) {
    const string jsonInvalidStr = "]]]}}}_THIS_IS_AN_INVALID_JSON_}}}]]]";
    auto json = WRAPD(TWDataCreateWithBytes((const uint8_t*)jsonInvalidStr.c_str(), jsonInvalidStr.length()));
    const auto nokey = WRAP(TWStoredKey, TWStoredKeyImportJSON(json.get()));
    EXPECT_EQ(nokey, nullptr);
}

TEST(TWStoredKey, fixAddresses) {
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    
    const auto key = createAStoredKey(TWCoinTypeBitcoin, password.get());
    EXPECT_TRUE(TWStoredKeyFixAddresses(key.get(), password.get()));
}

// In this test, we add a TON account with an outdated bounceable (`EQ`) address to the key storage,
// and then check if `TWStoredKeyUpdateAddress` re-derives non-bounceable `UQ` instead.
TEST(TWStoredKey, UpdateAddressWithMnemonic) {
    const auto keyName = STRING("key");
    const string passwordString = "password";
    const auto password = WRAPD(TWDataCreateWithBytes((const uint8_t*)passwordString.c_str(), passwordString.size()));

    // Create stored key with a dummy Bitcoin account.
    auto key = createAStoredKey(TWCoinTypeBitcoin, password.get());

    const auto oldAddress = "EQDSRYDMMez8BdcOuPEiaR6aJZpO6EjlIwmOBFn14mMbnUtk";
    const auto newAddress = "UQDSRYDMMez8BdcOuPEiaR6aJZpO6EjlIwmOBFn14mMbnRah";
    const auto derivationPath = "m/44'/607'/0'";
    const auto extPubKey = "";
    const auto pubKey = "b191d35f81aa8b144aa91c90a6b887e0b165ad9c2933b1c5266eb5c4e8bea241";

    // Add a TON account with an outdated address (bounceable).
    TWStoredKeyAddAccount(key.get(),
                          STRING(oldAddress).get(),
                          TWCoinTypeTON,
                          STRING(derivationPath).get(),
                          STRING(pubKey).get(),
                          STRING(extPubKey).get());
    EXPECT_EQ(TWStoredKeyAccountCount(key.get()), 2ul);

    // Last step - update TON account address.
    // Expect to have a non-bounceable address in the end.
    ASSERT_TRUE(TWStoredKeyUpdateAddress(key.get(), TWCoinTypeTON));
    const auto tonAccount = WRAP(TWAccount, TWStoredKeyAccountForCoin(key.get(), TWCoinTypeTON, nullptr));
    assertStringsEqual(WRAPS(TWAccountAddress(tonAccount.get())), newAddress);
}

// In this test, we add an Ethereum account with an outdated lowercase address to the key storage,
// and then check if `TWStoredKeyUpdateAddress` re-derives checksummed address instead.
TEST(TWStoredKey, UpdateAddressWithPrivateKey) {
    const auto keyName = STRING("key");
    const auto privateKey = DATA("3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266");
    const string passwordString = "password";
    const auto password = WRAPD(TWDataCreateWithBytes((const uint8_t*)passwordString.c_str(), passwordString.size()));

    // Create stored key with a dummy Bitcoin account.
    auto key = WRAP(TWStoredKey, TWStoredKeyImportPrivateKey(privateKey.get(), keyName.get(), password.get(), TWCoinTypeBitcoin));

    const auto oldAddress = "0xc2d7cf95645d33006175b78989035c7c9061d3f9";
    const auto newAddress = "0xC2D7CF95645D33006175B78989035C7c9061d3F9";
    const auto derivationPath = "m/44'/60'/0'";
    const auto extPubKey = "";
    const auto pubKey = "04efb99d9860f4dec4cb548a5722c27e9ef58e37fbab9719c5b33d55c216db49311221a01f638ce5f255875b194e0acaa58b19a89d2e56a864427298f826a7f887";

    // Add an Ethereum account with an outdated address (lowercase).
    TWStoredKeyAddAccount(key.get(),
                          STRING(oldAddress).get(),
                          TWCoinTypeEthereum,
                          STRING(derivationPath).get(),
                          STRING(pubKey).get(),
                          STRING(extPubKey).get());
    EXPECT_EQ(TWStoredKeyAccountCount(key.get()), 2ul);

    // Last step - update Ethereum account address.
    // Expect to have a checksummed address in the end.
    ASSERT_TRUE(TWStoredKeyUpdateAddress(key.get(), TWCoinTypeEthereum));
    const auto ethAccount = WRAP(TWAccount, TWStoredKeyAccountForCoin(key.get(), TWCoinTypeEthereum, nullptr));
    assertStringsEqual(WRAPS(TWAccountAddress(ethAccount.get())), newAddress);
}

TEST(TWStoredKey, updateAddressNoAssociatedAccounts) {
    const auto keyName = STRING("key");
    const string passwordString = "password";
    const auto password = WRAPD(TWDataCreateWithBytes((const uint8_t*)passwordString.c_str(), passwordString.size()));

    auto key = createAStoredKey(TWCoinTypeBitcoin, password.get());
    ASSERT_FALSE(TWStoredKeyUpdateAddress(key.get(), TWCoinTypeEthereum));
}

TEST(TWStoredKey, importInvalidKey) {
    auto bytes = TW::parse_hex("fffffffffffffffffffffffffffffffebaaedce6af48a03bbfd25e8cd0364141");
    auto data = WRAPD(TWDataCreateWithBytes(bytes.data(), bytes.size()));
    auto name = WRAPS(TWStringCreateWithUTF8Bytes("test"));
    auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(name.get())), TWStringSize(name.get())));

    auto eth = WRAP(TWStoredKey, TWStoredKeyImportPrivateKey(data.get(), name.get(), password.get(), TWCoinTypeEthereum));
    auto ont = WRAP(TWStoredKey, TWStoredKeyImportPrivateKey(data.get(), name.get(), password.get(), TWCoinTypeOntology));
    auto tezos = WRAP(TWStoredKey, TWStoredKeyImportPrivateKey(data.get(), name.get(), password.get(), TWCoinTypeTezos));

    ASSERT_EQ(eth, nullptr);
    ASSERT_EQ(ont, nullptr);
    ASSERT_NE(tezos, nullptr);
}

TEST(TWStoredKey, removeAccountForCoin) {
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("Test KeyStore"));
    auto key = WRAP(TWStoredKey, TWStoredKeyCreate(name.get(), password.get()));
    auto wallet = WRAP(TWHDWallet, TWStoredKeyWallet(key.get(), password.get()));
    
    ASSERT_NE(WRAP(TWAccount, TWStoredKeyAccountForCoin(key.get(), TWCoinTypeEthereum, wallet.get())).get(), nullptr);
    ASSERT_NE(WRAP(TWAccount, TWStoredKeyAccountForCoin(key.get(), TWCoinTypeBitcoin, wallet.get())).get(), nullptr);
    
    ASSERT_EQ(TWStoredKeyAccountCount(key.get()), 2ul);
    
    TWStoredKeyRemoveAccountForCoin(key.get(), TWCoinTypeBitcoin);
    
    ASSERT_EQ(TWStoredKeyAccountCount(key.get()), 1ul);
    
    ASSERT_NE(WRAP(TWAccount, TWStoredKeyAccountForCoin(key.get(), TWCoinTypeEthereum, nullptr)).get(), nullptr);
    ASSERT_EQ(WRAP(TWAccount, TWStoredKeyAccountForCoin(key.get(), TWCoinTypeBitcoin, nullptr)).get(), nullptr);
}

TEST(TWStoredKey, getWalletPasswordInvalid) {
    const auto name = WRAPS(TWStringCreateWithUTF8Bytes("name"));
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    
    const auto invalidString = WRAPS(TWStringCreateWithUTF8Bytes("_THIS_IS_INVALID_PASSWORD_"));
    const auto passwordInvalid = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t *>(TWStringUTF8Bytes(invalidString.get())), TWStringSize(invalidString.get())));
    
    auto key = WRAP(TWStoredKey, TWStoredKeyCreate(name.get(), password.get()));
    ASSERT_NE(WRAP(TWHDWallet, TWStoredKeyWallet(key.get(), password.get())).get(), nullptr);
    ASSERT_EQ(WRAP(TWHDWallet, TWStoredKeyWallet(key.get(), passwordInvalid.get())).get(), nullptr);
}

TEST(TWStoredKey, encryptionParameters) {
    const auto key = createDefaultStoredKey();
    const auto params = WRAPS(TWStoredKeyEncryptionParameters(key.get()));

    nlohmann::json jsonParams = nlohmann::json::parse(string(TWStringUTF8Bytes(params.get())));

    // compare some specific parameters
    EXPECT_EQ(jsonParams["kdfparams"]["n"], 16384);
    EXPECT_EQ(std::string(jsonParams["cipherparams"]["iv"]).length(), 32ul);

    // compare all keys, except dynamic ones (like cipherparams/iv)
    jsonParams["cipherparams"] = {};
    jsonParams["ciphertext"] = "<ciphertext>";
    jsonParams["kdfparams"]["salt"] = "<salt>";
    jsonParams["mac"] = "<mac>";
    const auto params2 = jsonParams.dump();
    assertJSONEqual(params2, R"(
        {
            "cipher": "aes-128-ctr",
            "cipherparams": null,
            "ciphertext": "<ciphertext>",
            "kdf": "scrypt",
            "kdfparams": {
                "dklen": 32,
                "n": 16384,
                "p": 4,
                "r": 8,
                "salt": "<salt>"
            },
            "mac": "<mac>"
        }
    )");
}

TEST(TWStoredKey, storeInvalidPath) {
    const auto key = createDefaultStoredKey();
    const auto invalidPath = WRAPS(TWStringCreateWithUTF8Bytes("/non-existing/file/path.json"));
    EXPECT_FALSE(TWStoredKeyStore(key.get(), invalidPath.get()));
}

TEST(TWStoredKey, storeWithTemporaryFileSuccess) {
    const auto key = createDefaultStoredKey();
    const auto outFileName = string(getTestTempDir() + "/TWStoredKey_storeWithTmp.json");
    const auto tmpFileName = string(getTestTempDir() + "/TWStoredKey_storeWithTmp.json.tmp");
    const auto outFileNameStr = WRAPS(TWStringCreateWithUTF8Bytes(outFileName.c_str()));
    const auto tmpFileNameStr = WRAPS(TWStringCreateWithUTF8Bytes(tmpFileName.c_str()));

    EXPECT_TRUE(TWStoredKeyStoreWithTemporaryFile(key.get(), outFileNameStr.get(), tmpFileNameStr.get()));

    // The temp file must have been renamed away — only the final file should exist.
    EXPECT_FALSE(ifstream(std::filesystem::u8path(tmpFileName)).is_open());

    // The final file must be readable and parse as a valid StoredKey.
    auto json = readFileData(outFileName);
    EXPECT_GT(json.size(), 20ul);
    const auto reloaded = WRAP(TWStoredKey, TWStoredKeyImportJSON(WRAPD(TWDataCreateWithData(&json)).get()));
    ASSERT_NE(reloaded.get(), nullptr);
    const auto name = WRAPS(TWStoredKeyName(reloaded.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(name.get())), "name");
}

TEST(TWStoredKey, storeWithTemporaryFileInvalidPath) {
    const auto key = createDefaultStoredKey();
    const auto invalidPath = WRAPS(TWStringCreateWithUTF8Bytes("/non-existing/file/path.json"));
    const auto tmpFileName = string(getTestTempDir() + "/TWStoredKey_storeWithTmpInvalidPath.json.tmp");
    const auto tmpFileNameStr = WRAPS(TWStringCreateWithUTF8Bytes(tmpFileName.c_str()));

    EXPECT_FALSE(TWStoredKeyStoreWithTemporaryFile(key.get(), invalidPath.get(), tmpFileNameStr.get()));
}

TEST(TWStoredKey, storeWithTemporaryFileReplacesExisting) {
    const auto key = createDefaultStoredKey();
    const string target = getTestTempDir() + "/TWStoredKey_replace.json";
    const string temporary = target + ".tmp";
    {
        ofstream file(std::filesystem::u8path(target));
        file << "old contents";
    }
    const auto targetString = WRAPS(TWStringCreateWithUTF8Bytes(target.c_str()));
    const auto temporaryString = WRAPS(TWStringCreateWithUTF8Bytes(temporary.c_str()));
    ASSERT_TRUE(TWStoredKeyStoreWithTemporaryFile(key.get(), targetString.get(), temporaryString.get()));
    EXPECT_FALSE(ifstream(std::filesystem::u8path(temporary)).is_open());
    const auto loaded = WRAP(TWStoredKey, TWStoredKeyLoad(targetString.get()));
    ASSERT_NE(loaded.get(), nullptr);
    const auto name = WRAPS(TWStoredKeyName(loaded.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(name.get())), "name");
    std::filesystem::remove(std::filesystem::u8path(target));
}

#ifdef _WIN32
TEST(TWStoredKey, storeWithTemporaryFileUTF8Path) {
    const auto key = createDefaultStoredKey();
    const string target = getTestTempDir() + "/TWStoredKey_\xE5\xAF\x86\xE9\x92\xA5.json";
    const string temporary = target + ".tmp";
    const auto targetString = WRAPS(TWStringCreateWithUTF8Bytes(target.c_str()));
    const auto temporaryString = WRAPS(TWStringCreateWithUTF8Bytes(temporary.c_str()));
    ASSERT_TRUE(TWStoredKeyStoreWithTemporaryFile(key.get(), targetString.get(), temporaryString.get()));
    ASSERT_NE(WRAP(TWStoredKey, TWStoredKeyLoad(targetString.get())).get(), nullptr);
    EXPECT_FALSE(std::filesystem::exists(std::filesystem::u8path(temporary)));
    std::filesystem::remove(std::filesystem::u8path(target));
}

TEST(TWStoredKey, storeWithTemporaryFileLockedDestination) {
    const auto key = createDefaultStoredKey();
    const string target = getTestTempDir() + "/TWStoredKey_locked.json";
    const string temporary = target + ".tmp";
    const string sentinel = "original key contents";
    {
        ofstream file(std::filesystem::u8path(target));
        file << sentinel;
    }
    const auto lock = CreateFileW(std::filesystem::u8path(target).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    ASSERT_NE(lock, INVALID_HANDLE_VALUE);
    const auto targetString = WRAPS(TWStringCreateWithUTF8Bytes(target.c_str()));
    const auto temporaryString = WRAPS(TWStringCreateWithUTF8Bytes(temporary.c_str()));
    const auto stored = TWStoredKeyStoreWithTemporaryFile(key.get(), targetString.get(), temporaryString.get());
    CloseHandle(lock);
    EXPECT_FALSE(stored);
    EXPECT_FALSE(ifstream(std::filesystem::u8path(temporary)).is_open());
    const auto contents = readFileData(target);
    EXPECT_EQ(string(contents.begin(), contents.end()), sentinel);
    std::filesystem::remove(std::filesystem::u8path(target));
}

TEST(TWStoredKey, storeWithTemporaryFileSameDestination) {
    const auto key = createDefaultStoredKey();
    const string target = getTestTempDir() + "/TWStoredKey_same.json";
    const string sentinel = "original key contents";
    {
        ofstream file(std::filesystem::u8path(target));
        file << sentinel;
    }
    const auto targetString = WRAPS(TWStringCreateWithUTF8Bytes(target.c_str()));
    EXPECT_FALSE(TWStoredKeyStoreWithTemporaryFile(key.get(), targetString.get(), targetString.get()));
    const auto contents = readFileData(target);
    EXPECT_EQ(string(contents.begin(), contents.end()), sentinel);
    std::filesystem::remove(std::filesystem::u8path(target));
}
#endif

TEST(TWStoredKey, storeWithTemporaryFileInvalidTempPath) {
    const auto key = createDefaultStoredKey();
    const auto outFileName = string(getTestTempDir() + "/TWStoredKey_storeWithTmpInvalidTmp.json");
    const auto outFileNameStr = WRAPS(TWStringCreateWithUTF8Bytes(outFileName.c_str()));
    const auto invalidTmpPath = WRAPS(TWStringCreateWithUTF8Bytes("/non-existing/file/path.tmp"));

    // Write known sentinel content to the destination file so we can verify it is untouched.
    const string sentinel = "{\"sentinel\":true}";
    {
        ofstream f(std::filesystem::u8path(outFileName));
        f << sentinel;
    }

    EXPECT_FALSE(TWStoredKeyStoreWithTemporaryFile(key.get(), outFileNameStr.get(), invalidTmpPath.get()));

    // The destination file must be unchanged.
    ifstream ifs(std::filesystem::u8path(outFileName));
    ASSERT_TRUE(ifs.is_open());
    const string actual((istreambuf_iterator<char>(ifs)), istreambuf_iterator<char>());
    EXPECT_EQ(actual, sentinel);
}

TEST(TWStoredKey, fixScryptWithEmptySaltAes256Ctr) {
    const auto filename = WRAPS(TWStringCreateWithUTF8Bytes((TESTS_ROOT + "/common/Keystore/Data/scrypt-empty-salt-aes-256-ctr.json").c_str()));
    const auto key = WRAP(TWStoredKey, TWStoredKeyLoad(filename.get()));
    ASSERT_NE(key, nullptr);

    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t*>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));

    // Verify pre-fix state.
    const auto keyId = WRAPS(TWStoredKeyIdentifier(key.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(keyId.get())), "a1357f23-333f-4efb-99ab-ec212c275810");
    const auto keyName = WRAPS(TWStoredKeyName(key.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(keyName.get())), "name");
    ASSERT_EQ(TWStoredKeyAccountCount(key.get()), 1ul);
    const auto account = WRAP(TWAccount, TWStoredKeyAccount(key.get(), 0));
    EXPECT_EQ(TWAccountCoin(account.get()), TWCoinTypeTron);
    const auto address = WRAPS(TWAccountAddress(account.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(address.get())), "TMdz5HbKCqU1y5M9o5KW9yf1SZCLsLzHiU");

    const auto jsonDataBefore = WRAPD(TWStoredKeyExportJSON(key.get()));
    ASSERT_NE(jsonDataBefore, nullptr);
    const auto jsonBefore = nlohmann::json::parse(string(reinterpret_cast<const char*>(TWDataBytes(jsonDataBefore.get())), TWDataSize(jsonDataBefore.get())));
    EXPECT_EQ(jsonBefore["type"], "mnemonic");
    EXPECT_EQ(jsonBefore["crypto"]["cipher"], "aes-256-ctr");
    const auto saltBefore = jsonBefore["crypto"]["kdfparams"]["salt"].get<std::string>();
    const auto macBefore  = jsonBefore["crypto"]["mac"].get<std::string>();
    const auto ctBefore   = jsonBefore["crypto"]["ciphertext"].get<std::string>();
    const auto ivBefore   = jsonBefore["crypto"]["cipherparams"]["iv"].get<std::string>();
    EXPECT_EQ(saltBefore, "");

    EXPECT_TRUE(TWStoredKeyFixEncryption(key.get(), password.get()));

    // id, name, accounts, and cipher must be unchanged.
    const auto keyIdAfter = WRAPS(TWStoredKeyIdentifier(key.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(keyIdAfter.get())), "a1357f23-333f-4efb-99ab-ec212c275810");
    const auto keyNameAfter = WRAPS(TWStoredKeyName(key.get()));
    EXPECT_EQ(string(TWStringUTF8Bytes(keyNameAfter.get())), "name");
    ASSERT_EQ(TWStoredKeyAccountCount(key.get()), 1ul);

    const auto jsonDataAfter = WRAPD(TWStoredKeyExportJSON(key.get()));
    ASSERT_NE(jsonDataAfter, nullptr);
    const auto jsonAfter = nlohmann::json::parse(string(reinterpret_cast<const char*>(TWDataBytes(jsonDataAfter.get())), TWDataSize(jsonDataAfter.get())));
    EXPECT_EQ(jsonAfter["crypto"]["cipher"], "aes-256-ctr");

    // Salt must now be 32 bytes (64 hex chars) and no longer empty.
    const auto saltAfter = jsonAfter["crypto"]["kdfparams"]["salt"].get<std::string>();
    EXPECT_EQ(saltAfter.size(), 64ul);
    EXPECT_NE(saltAfter, saltBefore);

    // Other kdfparams must be preserved.
    EXPECT_EQ(jsonAfter["crypto"]["kdfparams"]["n"], 262144);
    EXPECT_EQ(jsonAfter["crypto"]["kdfparams"]["r"], 8);
    EXPECT_EQ(jsonAfter["crypto"]["kdfparams"]["p"], 1);
    EXPECT_EQ(jsonAfter["crypto"]["kdfparams"]["dklen"], 32);

    // MAC, ciphertext, and IV must all have changed due to re-encryption.
    EXPECT_NE(jsonAfter["crypto"]["mac"].get<std::string>(), macBefore);
    EXPECT_NE(jsonAfter["crypto"]["ciphertext"].get<std::string>(), ctBefore);
    EXPECT_NE(jsonAfter["crypto"]["cipherparams"]["iv"].get<std::string>(), ivBefore);

    // The mnemonic must still be recoverable after re-encryption.
    const auto mnemonic = WRAPS(TWStoredKeyDecryptMnemonic(key.get(), password.get()));
    ASSERT_NE(mnemonic, nullptr);
    EXPECT_EQ(string(TWStringUTF8Bytes(mnemonic.get())), "team engine square letter hero song dizzy scrub tornado fabric divert saddle");
}

TEST(TWStoredKey, FixEncryptionWrongPassword) {
    const auto filename = WRAPS(TWStringCreateWithUTF8Bytes((TESTS_ROOT + "/common/Keystore/Data/scrypt-empty-salt-aes-256-ctr.json").c_str()));
    const auto key = WRAP(TWStoredKey, TWStoredKeyLoad(filename.get()));
    ASSERT_NE(key, nullptr);

    const auto jsonDataBefore = WRAPD(TWStoredKeyExportJSON(key.get()));
    ASSERT_NE(jsonDataBefore, nullptr);
    const auto jsonBefore = string(reinterpret_cast<const char*>(TWDataBytes(jsonDataBefore.get())), TWDataSize(jsonDataBefore.get()));

    const auto wrongPasswordString = WRAPS(TWStringCreateWithUTF8Bytes("wrong-password"));
    const auto wrongPassword = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t*>(TWStringUTF8Bytes(wrongPasswordString.get())), TWStringSize(wrongPasswordString.get())));

    EXPECT_FALSE(TWStoredKeyFixEncryption(key.get(), wrongPassword.get()));

    // JSON must be unchanged - a failed fix must leave the key untouched.
    const auto jsonDataAfter = WRAPD(TWStoredKeyExportJSON(key.get()));
    ASSERT_NE(jsonDataAfter, nullptr);
    const auto jsonAfter = string(reinterpret_cast<const char*>(TWDataBytes(jsonDataAfter.get())), TWDataSize(jsonDataAfter.get()));
    EXPECT_EQ(jsonAfter, jsonBefore);
}

TEST(TWStoredKey, AddAccountDerivationInvalidPath) {
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t*>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto key = createAStoredKey(TWCoinTypeBitcoin, password.get());
    const auto countBefore = TWStoredKeyAccountCount(key.get());

    // Must not throw or crash — invalid path is silently ignored.
    TWStoredKeyAddAccountDerivation(
        key.get(),
        WRAPS(TWStringCreateWithUTF8Bytes("bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny")).get(),
        TWCoinTypeBitcoin,
        TWDerivationDefault,
        WRAPS(TWStringCreateWithUTF8Bytes("m/2147483648")).get(),
        WRAPS(TWStringCreateWithUTF8Bytes("")).get(),
        WRAPS(TWStringCreateWithUTF8Bytes("")).get()
    );
    EXPECT_EQ(TWStoredKeyAccountCount(key.get()), countBefore);
}

TEST(TWStoredKey, RemoveAccountForCoinDerivationPathInvalidPath) {
    const auto passwordString = WRAPS(TWStringCreateWithUTF8Bytes("password"));
    const auto password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t*>(TWStringUTF8Bytes(passwordString.get())), TWStringSize(passwordString.get())));
    const auto key = createAStoredKey(TWCoinTypeBitcoin, password.get());
    const auto countBefore = TWStoredKeyAccountCount(key.get());

    // Must not throw or crash — invalid path is silently ignored.
    TWStoredKeyRemoveAccountForCoinDerivationPath(
        key.get(),
        TWCoinTypeBitcoin,
        WRAPS(TWStringCreateWithUTF8Bytes("m/2147483648")).get()
    );
    EXPECT_EQ(TWStoredKeyAccountCount(key.get()), countBefore);
}
