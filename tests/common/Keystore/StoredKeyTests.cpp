// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include "Keystore/StoredKey.h"

#include "Bitcoin/Address.h"
#include "Coin.h"
#include "Data.h"
#include "HexCoding.h"
#include "Mnemonic.h"
#include "PrivateKey.h"

#include <gtest/gtest.h>
#include <filesystem>
#include <stdexcept>

extern std::string TESTS_ROOT;

namespace TW::Keystore::tests {

using namespace std;

const auto passwordString = "password";
const auto gPassword = TW::data(string(passwordString));
const auto gMnemonic = "team engine square letter hero song dizzy scrub tornado fabric divert saddle";
const TWCoinType coinTypeBc = TWCoinTypeBitcoin;
const TWCoinType coinTypeBnb = TWCoinTypeBinance;
const TWCoinType coinTypeBsc = TWCoinTypeSmartChain;
const TWCoinType coinTypeEth = TWCoinTypeEthereum;
const TWCoinType coinTypeBscLegacy = TWCoinTypeSmartChainLegacy;

const std::string testDataPath(const char* subpath) {
    return TESTS_ROOT + "/common/Keystore/Data/" + subpath;
}

TEST(StoredKey, CreateWithMnemonic) {
    auto key = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelDefault);
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);
    const Data mnemo2Data = key.payload.decrypt(gPassword).get();
    EXPECT_EQ(string(mnemo2Data.begin(), mnemo2Data.end()), string(gMnemonic));
    EXPECT_EQ(key.accounts.size(), 0ul);
    EXPECT_EQ(key.wallet(gPassword).getMnemonic(), string(gMnemonic));

    const auto json = key.json();
    EXPECT_EQ(json["name"], "name");
    EXPECT_EQ(json["type"], "mnemonic");
    EXPECT_EQ(json["version"], 3);
    // Salt is 32 bytes, encoded as hex.
    EXPECT_EQ(json["crypto"]["kdfparams"]["salt"].get<std::string>().size(), 64ul);
}

TEST(StoredKey, CreateWithMnemonicInvalid) {
    try {
        auto key = StoredKey::createWithMnemonic("name", gPassword, "_THIS_IS_NOT_A_VALID_MNEMONIC_", TWStoredKeyEncryptionLevelDefault);
    } catch (std::invalid_argument&) {
        // expected exception OK
        return;
    }
    FAIL() << "Missing excpected excpetion";
}

TEST(StoredKey, CreateWithMnemonicRandom) {
    const auto key = StoredKey::createWithMnemonicRandom("name", gPassword, TWStoredKeyEncryptionLevelDefault);
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);
    // random mnemonic: check only length and validity
    const Data mnemo2Data = key.payload.decrypt(gPassword).get();
    EXPECT_TRUE(mnemo2Data.size() >= 36);
    EXPECT_TRUE(Mnemonic::isValid(string(mnemo2Data.begin(), mnemo2Data.end())));
    EXPECT_EQ(key.accounts.size(), 0ul);
}

TEST(StoredKey, CreateWithMnemonicAddDefaultAddress) {
    auto key = StoredKey::createWithMnemonicAddDefaultAddress("name", gPassword, gMnemonic, coinTypeBc);
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);

    const Data mnemo2Data = key.payload.decrypt(gPassword).get();

    EXPECT_EQ(string(mnemo2Data.begin(), mnemo2Data.end()), string(gMnemonic));
    EXPECT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].coin, coinTypeBc);
    EXPECT_EQ(key.accounts[0].address, "bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny");
    EXPECT_EQ(key.accounts[0].publicKey, "02df6fc590ab3101bbe0bb5765cbaeab9b5dcfe09ac9315d707047cbd13bc7e006");
    EXPECT_EQ(key.accounts[0].extendedPublicKey, "zpub6qbsWdbcKW9sC6shTKK4VEhfWvDCoWpfLnnVfYKHLHt31wKYUwH3aFDz4WLjZvjHZ5W4qVEyk37cRwzTbfrrT1Gnu8SgXawASnkdQ994atn");
    EXPECT_EQ(hex(key.privateKey(coinTypeBc, gPassword).bytes), "d2568511baea8dc347f14c4e0479eb8ebe29eb5f664ed796e755896250ffd11f");
}

TEST(StoredKey, CreateWithMnemonicAddDefaultAddressAes192Ctr) {
    auto key = StoredKey::createWithMnemonicAddDefaultAddress("name", gPassword, gMnemonic, coinTypeBc, TWStoredKeyEncryptionAes192Ctr);
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);
    auto header = key.payload;
    EXPECT_EQ(header.params.cipher(), "aes-192-ctr");
    const Data mnemo2Data = key.payload.decrypt(gPassword).get();

    EXPECT_EQ(string(mnemo2Data.begin(), mnemo2Data.end()), string(gMnemonic));
    EXPECT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].coin, coinTypeBc);
    EXPECT_EQ(key.accounts[0].address, "bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny");
    EXPECT_EQ(key.accounts[0].publicKey, "02df6fc590ab3101bbe0bb5765cbaeab9b5dcfe09ac9315d707047cbd13bc7e006");
    EXPECT_EQ(key.accounts[0].extendedPublicKey, "zpub6qbsWdbcKW9sC6shTKK4VEhfWvDCoWpfLnnVfYKHLHt31wKYUwH3aFDz4WLjZvjHZ5W4qVEyk37cRwzTbfrrT1Gnu8SgXawASnkdQ994atn");
    EXPECT_EQ(hex(key.privateKey(coinTypeBc, gPassword).bytes), "d2568511baea8dc347f14c4e0479eb8ebe29eb5f664ed796e755896250ffd11f");
}

TEST(StoredKey, CreateWithMnemonicAddDefaultAddressAes256Ctr) {
    auto key = StoredKey::createWithMnemonicAddDefaultAddress("name", gPassword, gMnemonic, coinTypeBc, TWStoredKeyEncryptionAes256Ctr);
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);
    auto header = key.payload;
    EXPECT_EQ(header.params.cipher(), "aes-256-ctr");
    const Data mnemo2Data = key.payload.decrypt(gPassword).get();

    EXPECT_EQ(string(mnemo2Data.begin(), mnemo2Data.end()), string(gMnemonic));
    EXPECT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].coin, coinTypeBc);
    EXPECT_EQ(key.accounts[0].address, "bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny");
    EXPECT_EQ(key.accounts[0].publicKey, "02df6fc590ab3101bbe0bb5765cbaeab9b5dcfe09ac9315d707047cbd13bc7e006");
    EXPECT_EQ(key.accounts[0].extendedPublicKey, "zpub6qbsWdbcKW9sC6shTKK4VEhfWvDCoWpfLnnVfYKHLHt31wKYUwH3aFDz4WLjZvjHZ5W4qVEyk37cRwzTbfrrT1Gnu8SgXawASnkdQ994atn");
    EXPECT_EQ(hex(key.privateKey(coinTypeBc, gPassword).bytes), "d2568511baea8dc347f14c4e0479eb8ebe29eb5f664ed796e755896250ffd11f");
}

TEST(StoredKey, CreateWithPrivateKeyAddDefaultAddress) {
    const auto privateKey = parse_hex("3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266");
    auto key = StoredKey::createWithPrivateKeyAddDefaultAddress("name", gPassword, coinTypeBc, privateKey);
    EXPECT_EQ(key.type, StoredKeyType::privateKey);
    EXPECT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].coin, coinTypeBc);
    EXPECT_EQ(key.accounts[0].address, "bc1q375sq4kl2nv0mlmup3vm8znn4eqwu7mt6hkwhr");
    EXPECT_EQ(hex(key.privateKey(coinTypeBc, gPassword).bytes), hex(privateKey));

    const auto json = key.json();
    EXPECT_EQ(json["name"], "name");
    EXPECT_EQ(json["type"], "private-key");
    EXPECT_EQ(json["version"], 3);
}

TEST(StoredKey, CreateWithPrivateKeyAddDefaultAddressAes192Ctr) {
    const auto privateKey = parse_hex("3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266");
    auto key = StoredKey::createWithPrivateKeyAddDefaultAddress("name", gPassword, coinTypeBc, privateKey, TWStoredKeyEncryptionAes192Ctr);
    auto header = key.payload;
    EXPECT_EQ(header.params.cipher(), "aes-192-ctr");
    EXPECT_EQ(key.type, StoredKeyType::privateKey);
    EXPECT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].coin, coinTypeBc);
    EXPECT_EQ(key.accounts[0].address, "bc1q375sq4kl2nv0mlmup3vm8znn4eqwu7mt6hkwhr");
    EXPECT_EQ(hex(key.privateKey(coinTypeBc, gPassword).bytes), hex(privateKey));

    const auto json = key.json();
    EXPECT_EQ(json["name"], "name");
    EXPECT_EQ(json["type"], "private-key");
    EXPECT_EQ(json["version"], 3);
}

TEST(StoredKey, CreateWithPrivateKeyAddDefaultAddressAes256Ctr) {
    const auto privateKey = parse_hex("3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266");
    auto key = StoredKey::createWithPrivateKeyAddDefaultAddress("name", gPassword, coinTypeBc, privateKey, TWStoredKeyEncryptionAes256Ctr);
    auto header = key.payload;
    EXPECT_EQ(header.params.cipher(), "aes-256-ctr");
    EXPECT_EQ(key.type, StoredKeyType::privateKey);
    EXPECT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].coin, coinTypeBc);
    EXPECT_EQ(key.accounts[0].address, "bc1q375sq4kl2nv0mlmup3vm8znn4eqwu7mt6hkwhr");
    EXPECT_EQ(hex(key.privateKey(coinTypeBc, gPassword).bytes), hex(privateKey));

    const auto json = key.json();
    EXPECT_EQ(json["name"], "name");
    EXPECT_EQ(json["type"], "private-key");
    EXPECT_EQ(json["version"], 3);
}

TEST(StoredKey, CreateWithPrivateKeyAddDefaultAddressInvalid) {
    try {
        const auto privateKeyInvalid = parse_hex("0001020304");
        auto key = StoredKey::createWithPrivateKeyAddDefaultAddress("name", gPassword, coinTypeBc, privateKeyInvalid);
    } catch (std::invalid_argument&) {
        // expected exception ok
        return;
    }
    FAIL() << "Missing expected exception";
}

TEST(StoredKey, AccountGetCreate) {
    auto key = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelDefault);
    EXPECT_EQ(key.accounts.size(), 0ul);

    // not exists
    EXPECT_FALSE(key.account(coinTypeBc).has_value());
    EXPECT_EQ(key.accounts.size(), 0ul);

    auto wallet = key.wallet(gPassword);
    // not exists, wallet null, not create
    EXPECT_FALSE(key.account(coinTypeBc, nullptr).has_value());
    EXPECT_EQ(key.accounts.size(), 0ul);

    // not exists, wallet nonnull, create
    std::optional<Account> acc3 = key.account(coinTypeBc, &wallet);
    EXPECT_TRUE(acc3.has_value());
    EXPECT_EQ(acc3->coin, coinTypeBc);
    EXPECT_EQ(key.accounts.size(), 1ul);

    // exists
    std::optional<Account> acc4 = key.account(coinTypeBc);
    EXPECT_TRUE(acc4.has_value());
    EXPECT_EQ(acc4->coin, coinTypeBc);
    EXPECT_EQ(key.accounts.size(), 1ul);

    // exists, wallet nonnull, not create
    std::optional<Account> acc5 = key.account(coinTypeBc, &wallet);
    EXPECT_TRUE(acc5.has_value());
    EXPECT_EQ(acc5->coin, coinTypeBc);
    EXPECT_EQ(key.accounts.size(), 1ul);

    // exists, wallet null, not create
    std::optional<Account> acc6 = key.account(coinTypeBc, nullptr);
    EXPECT_TRUE(acc6.has_value());
    EXPECT_EQ(acc6->coin, coinTypeBc);
    EXPECT_EQ(key.accounts.size(), 1ul);
}

TEST(StoredKey, AccountGetDoesntChange) {
    auto key = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelDefault);
    auto wallet = key.wallet(gPassword);
    EXPECT_EQ(key.accounts.size(), 0ul);

    vector<TWCoinType> coins = {coinTypeBc, coinTypeEth, coinTypeBnb};
    // retrieve multiple accounts, which will be created
    vector<Account> accounts;
    for (auto coin : coins) {
        std::optional<Account> account = key.account(coin, &wallet);
        accounts.push_back(*account);

        // check
        ASSERT_TRUE(account.has_value());
        EXPECT_EQ(account->coin, coin);
    }

    // Check again; make sure returned references don't change
    for (auto i = 0ul; i < accounts.size(); ++i) {
        // check
        EXPECT_EQ(accounts[i].coin, coins[i]);
    }
}

TEST(StoredKey, AddRemoveAccount) {
    auto key = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelDefault);
    EXPECT_EQ(key.accounts.size(), 0ul);

    {
        const auto derivationPath = DerivationPath("m/84'/0'/0'/0/0");
        key.addAccount("bc1qaucw06s3agez8tyyk4zj9kt0q2934e3mcewdpf", coinTypeBc, TWDerivationDefault, derivationPath, "", "zpub6rxtad3SPT1C5GUDjPiKQ5oJN5DBeMbdUR7LrdYt12VbU7TBSpGUkdLvfVYGuj1N5edkDoZ3bu1fdN1HprQYfCBdsSH5CaAAygHGsanwtTe");
        EXPECT_EQ(key.accounts.size(), 1ul);
    }
    {
        const auto derivationPath = DerivationPath("m/714'/0'/0'/0/0");
        key.addAccount("bnb1utrnnjym7ustgw7pgyvtmnxay4qmt3ahh276nu", coinTypeBnb, TWDerivationDefault, derivationPath, "", "");
        key.addAccount("0x23b02dC8f67eD6cF8DCa47935791954286ffe7c9", coinTypeBsc, TWDerivationDefault, derivationPath, "", "");
        EXPECT_EQ(key.accounts.size(), 3ul);
    }
    {
        const auto derivationPath = DerivationPath("m/60'/0'/0'/0/0");
        key.addAccount("0xC0d97f61A84A0708225F15d54978D628Fe2C5E62", coinTypeEth, TWDerivationDefault, derivationPath, "", "");
        key.addAccount("0xC0d97f61A84A0708225F15d54978D628Fe2C5E62", coinTypeBscLegacy, TWDerivationDefault, derivationPath, "", "");
        EXPECT_EQ(key.accounts.size(), 5ul);
    }

    key.removeAccount(coinTypeBc);
    key.removeAccount(coinTypeBnb);
    key.removeAccount(coinTypeBsc);
    key.removeAccount(coinTypeEth);
    key.removeAccount(coinTypeBscLegacy);
    EXPECT_EQ(key.accounts.size(), 0ul);
}

TEST(StoredKey, AddRemoveAccountDerivation) {
    auto key = StoredKey::createWithMnemonic("name", Data(), gMnemonic, TWStoredKeyEncryptionLevelDefault);
    EXPECT_EQ(key.accounts.size(), 0ul);

    const auto derivationPath = DerivationPath("m/84'/0'/0'/0/0");
    {
        key.addAccount("bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny", coinTypeBc, TWDerivationDefault, derivationPath, "", "zpub6qbsWdbcKW9sC6shTKK4VEhfWvDCoWpfLnnVfYKHLHt31wKYUwH3aFDz4WLjZvjHZ5W4qVEyk37cRwzTbfrrT1Gnu8SgXawASnkdQ994atn");
        EXPECT_EQ(key.accounts.size(), 1ul);
    }
    {
        key.addAccount("1NyRyFewhZcWMa9XCj3bBxSXPXyoSg8dKz", coinTypeBc, TWDerivationBitcoinLegacy, derivationPath, "", "xpub6CR52eaUuVb4kXAVyHC2i5ZuqJ37oWNPZFtjXaazFPXZD45DwWBYEBLdrF7fmCR9pgBuCA9Q57zZfyJjDUBDNtWkhWuGHNYKLgDHpqrHsxV");
        EXPECT_EQ(key.accounts.size(), 2ul);
    }

    key.removeAccount(coinTypeBc, TWDerivationDefault);
    EXPECT_EQ(key.accounts.size(), 1ul);
    key.removeAccount(coinTypeBc, TWDerivationDefault); // try 2nd time
    EXPECT_EQ(key.accounts.size(), 1ul);
    key.removeAccount(coinTypeBc, TWDerivationBitcoinLegacy);
    EXPECT_EQ(key.accounts.size(), 0ul);
    key.removeAccount(coinTypeBc, TWDerivationBitcoinLegacy); // try 2nd time
    EXPECT_EQ(key.accounts.size(), 0ul);
}

TEST(StoredKey, AddRemoveAccountDerivationPath) {
    auto key = StoredKey::createWithMnemonic("name", Data(), gMnemonic, TWStoredKeyEncryptionLevelDefault);
    EXPECT_EQ(key.accounts.size(), 0ul);

    const auto derivationPath0 = DerivationPath("m/84'/0'/0'/0/0");
    {
        key.addAccount("bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny", coinTypeBc, TWDerivationDefault, derivationPath0, "", "zpub6qbsWdbcKW9sC6shTKK4VEhfWvDCoWpfLnnVfYKHLHt31wKYUwH3aFDz4WLjZvjHZ5W4qVEyk37cRwzTbfrrT1Gnu8SgXawASnkdQ994atn");
        EXPECT_EQ(key.accounts.size(), 1ul);
    }
    const auto derivationPath1 = DerivationPath("m/84'/0'/0'/1/0");
    {
        key.addAccount("bc1qumuzptwdr6jlsqum8jnzz80rdg8nx6x29m2qpu", coinTypeBc, TWDerivationDefault, derivationPath1, "", "zpub6rxtad3SPT1C5GUDjPiKQ5oJN5DBeMbdUR7LrdYt12VbU7TBSpGUkdLvfVYGuj1N5edkDoZ3bu1fdN1HprQYfCBdsSH5CaAAygHGsanwtTe");
        EXPECT_EQ(key.accounts.size(), 2ul);
    }

    key.removeAccount(coinTypeBc, derivationPath0);
    EXPECT_EQ(key.accounts.size(), 1ul);
    key.removeAccount(coinTypeBc, derivationPath0); // try 2nd time
    EXPECT_EQ(key.accounts.size(), 1ul);
    key.removeAccount(coinTypeBc, derivationPath1);
    EXPECT_EQ(key.accounts.size(), 0ul);
    key.removeAccount(coinTypeBc, derivationPath1); // try 2nd time
    EXPECT_EQ(key.accounts.size(), 0ul);
}

TEST(StoredKey, FixAddress) {
    {
        auto key = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelDefault);
        key.fixAddresses(gPassword);
    }
    {
        const auto privateKey = parse_hex("3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266");
        auto key = StoredKey::createWithPrivateKeyAddDefaultAddress("name", gPassword, coinTypeBc, privateKey);
        key.fixAddresses(gPassword);
    }
}

TEST(StoredKey, WalletInvalid) {
    const auto privateKey = parse_hex("3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266");
    auto key = StoredKey::createWithPrivateKeyAddDefaultAddress("name", gPassword, coinTypeBc, privateKey);
    try {
        auto wallet = key.wallet(gPassword);
    } catch (std::invalid_argument&) {
        // expected exception ok
        return;
    }
    FAIL() << "Missing expected exception";
}

TEST(StoredKey, LoadNonexistent) {
    ASSERT_THROW(StoredKey::load(testDataPath("nonexistent.json")), invalid_argument);
}

TEST(StoredKey, LoadLegacyPrivateKey) {
    const auto key = StoredKey::load(testDataPath("legacy-private-key.json"));
    EXPECT_EQ(key.type, StoredKeyType::privateKey);
    EXPECT_EQ(key.id, "3051ca7d-3d36-4a4a-acc2-09e9083732b0");
    EXPECT_EQ(key.accounts[0].coin, TWCoinTypeEthereum);
    EXPECT_EQ(hex(key.payload.decrypt(TW::data("testpassword")).get()), "7a28b5ba57c53603b0b07b56bba752f7784bf506fa95edc395f5cf6c7514fe9d");
}

TEST(StoredKey, LoadLivepeerKey) {
    const auto key = StoredKey::load(testDataPath("livepeer.json"));
    EXPECT_EQ(key.type, StoredKeyType::privateKey);
    EXPECT_EQ(key.id, "70ea3601-ee21-4e94-a7e4-66255a987d22");
    EXPECT_EQ(key.accounts[0].coin, TWCoinTypeEthereum);
    EXPECT_EQ(hex(key.payload.decrypt(TW::data("Radchenko")).get()), "09b4379d9a41a71d94ee36357bccb4d77b45e7fd9307e2c0f673dd54c0558c73");
}

TEST(StoredKey, LoadPBKDF2Key) {
    const auto key = StoredKey::load(testDataPath("pbkdf2.json"));
    EXPECT_EQ(key.type, StoredKeyType::privateKey);
    EXPECT_EQ(key.id, "3198bc9c-6672-5ab3-d995-4942343ae5b6");

    const auto& payload = key.payload;
    ASSERT_TRUE(std::holds_alternative<PBKDF2Parameters>(payload.params.kdfParams));
    EXPECT_EQ(std::get<PBKDF2Parameters>(payload.params.kdfParams).desiredKeyLength, 32ul);
    EXPECT_EQ(std::get<PBKDF2Parameters>(payload.params.kdfParams).iterations, 262144ul);
    EXPECT_EQ(hex(std::get<PBKDF2Parameters>(payload.params.kdfParams).salt), "ae3cd4e7013836a3df6bd7241b12db061dbe2c6785853cce422d148a624ce0bd");

    EXPECT_EQ(hex(payload.decrypt(TW::data("testpassword")).get()), "7a28b5ba57c53603b0b07b56bba752f7784bf506fa95edc395f5cf6c7514fe9d");

    auto j = std::get<PBKDF2Parameters>(payload.params.kdfParams).json();
    auto expected = R"|({"c":262144,"dklen":32,"salt":"ae3cd4e7013836a3df6bd7241b12db061dbe2c6785853cce422d148a624ce0bd"})|";
    EXPECT_EQ(j.dump(), expected);
}

TEST(StoredKey, RandomPBKDF2Param) {
    auto p = PBKDF2Parameters();
    ASSERT_TRUE(p.salt.size() == 32ul);
}

TEST(StoredKey, LoadLegacyMnemonic) {
    const auto key = StoredKey::load(testDataPath("legacy-mnemonic.json"));
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);
    EXPECT_EQ(key.id, "629aad29-0b22-488e-a0e7-b4219d4f311c");

    const Data data = key.payload.decrypt(gPassword).get();
    const auto mnemonic = string(reinterpret_cast<const char*>(data.data()));
    EXPECT_EQ(mnemonic, "ripple scissors kick mammal hire column oak again sun offer wealth tomorrow wagon turn back");

    EXPECT_EQ(key.accounts[0].coin, TWCoinTypeEthereum);
    EXPECT_EQ(key.accounts[0].derivationPath.string(), "m/44'/60'/0'/0/0");
    EXPECT_EQ(key.accounts[0].address, "");
    EXPECT_EQ(key.accounts[1].coin, coinTypeBc);
    EXPECT_EQ(key.accounts[1].derivationPath.string(), "m/84'/0'/0'/0/0");
    EXPECT_EQ(key.accounts[1].address, "");
    EXPECT_EQ(key.accounts[1].extendedPublicKey, "zpub6r97AegwVxVbJeuDAWP5KQgX5y4Q6KyFUrsFQRn8yzSXrnmpwg1ZKHSWwECR1Kiqgr4h93WN5kdS48KC6hVFniuZHqVFXjULZZkCwurqyPn");
}

TEST(StoredKey, LoadFromWeb3j) {
    const auto key = StoredKey::load(testDataPath("web3j.json"));
    EXPECT_EQ(key.type, StoredKeyType::privateKey);
    EXPECT_EQ(key.id, "86066d8c-8dba-4d81-afd4-934e2a2b72a2");
    const auto password = parse_hex("2d6eefbfbd4622efbfbdefbfbd516718efbfbdefbfbdefbfbdefbfbd59efbfbd30efbfbdefbfbd3a4348efbfbd2aefbfbdefbfbd49efbfbd27efbfbd0638efbfbdefbfbdefbfbd4cefbfbd6befbfbdefbfbd6defbfbdefbfbd63efbfbd5aefbfbd61262b70efbfbdefbfbdefbfbdefbfbdefbfbdc7aa373163417cefbfbdefbfbdefbfbd44efbfbdefbfbd1d10efbfbdefbfbdefbfbd61dc9e5b124befbfbd11efbfbdefbfbd2fefbfbdefbfbd3d7c574868efbfbdefbfbdefbfbd37043b7b5c1a436471592f02efbfbd18efbfbdefbfbd2befbfbdefbfbd7218efbfbd6a68efbfbdcb8e5f3328773ec48174efbfbd67efbfbdefbfbdefbfbdefbfbdefbfbd2a31efbfbd7f60efbfbdd884efbfbd57efbfbd25efbfbd590459efbfbd37efbfbd2bdca20fefbfbdefbfbdefbfbdefbfbd39450113efbfbdefbfbdefbfbd454671efbfbdefbfbdd49fefbfbd47efbfbdefbfbdefbfbdefbfbd00efbfbdefbfbdefbfbdefbfbd05203f4c17712defbfbd7bd1bbdc967902efbfbdc98a77efbfbd707a36efbfbd12efbfbdefbfbd57c78cefbfbdefbfbdefbfbd10efbfbdefbfbdefbfbde1a1bb08efbfbdefbfbd26efbfbdefbfbd58efbfbdefbfbdc4b1efbfbd295fefbfbd0eefbfbdefbfbdefbfbd0e6eefbfbd");
    const Data data = key.payload.decrypt(password).get();
    EXPECT_EQ(hex(data), "043c5429c7872502531708ec0d821c711691402caf37ef7ba78a8c506f10653b");
}

TEST(StoredKey, ReadWallet) {
    const auto key = StoredKey::load(testDataPath("key.json"));

    EXPECT_EQ(key.type, StoredKeyType::privateKey);
    EXPECT_EQ(key.id, "e13b209c-3b2f-4327-bab0-3bef2e51630d");
    EXPECT_EQ(key.name, "Test Account");

    const auto header = key.payload;

    EXPECT_EQ(header.params.cipher(), "aes-128-ctr");
    EXPECT_EQ(hex(header.encrypted), "d172bf743a674da9cdad04534d56926ef8358534d458fffccd4e6ad2fbde479c");
    EXPECT_EQ(hex(header._mac), "2103ac29920d71da29f15d75b4a16dbe95cfd7ff8faea1056c33131d846e3097");
    EXPECT_EQ(hex(header.params.cipherParams.iv), "83dbcc02d8ccb40e466191a123791e0e");

    ASSERT_TRUE(std::holds_alternative<ScryptParameters>(header.params.kdfParams));
    EXPECT_EQ(std::get<ScryptParameters>(header.params.kdfParams).desiredKeyLength, 32ul);
    EXPECT_EQ(std::get<ScryptParameters>(header.params.kdfParams).n, 262144ul);
    EXPECT_EQ(std::get<ScryptParameters>(header.params.kdfParams).p, 8ul);
    EXPECT_EQ(std::get<ScryptParameters>(header.params.kdfParams).r, 1ul);
    EXPECT_EQ(hex(std::get<ScryptParameters>(header.params.kdfParams).salt), "ab0c7876052600dd703518d6fc3fe8984592145b591fc8fb5c6d43190334ba19");
}

TEST(StoredKey, ReadMyEtherWallet) {
    ASSERT_NO_THROW(StoredKey::load(testDataPath("myetherwallet.uu")));
}

TEST(StoredKey, InvalidPassword) {
    const auto key = StoredKey::load(testDataPath("key.json"));

    ASSERT_THROW(key.payload.decrypt(gPassword), DecryptionError);
}

TEST(StoredKey, InvalidIv) {
    ASSERT_THROW(StoredKey::load(testDataPath("invalid-iv.json")), std::invalid_argument);
}

TEST(StoredKey, LoadCbcEncrypted) {
    ASSERT_THROW(StoredKey::load(testDataPath("cbc-encrypted.json")), std::invalid_argument);
}

TEST(StoredKey, EmptyAccounts) {
    const auto key = StoredKey::load(testDataPath("empty-accounts.json"));

    ASSERT_NO_THROW(key.payload.decrypt(TW::data("testpassword")));
}

TEST(StoredKey, Decrypt) {
    const auto key = StoredKey::load(testDataPath("key.json"));
    const Data privateKey = key.payload.decrypt(TW::data("testpassword")).get();

    EXPECT_EQ(hex(privateKey), "7a28b5ba57c53603b0b07b56bba752f7784bf506fa95edc395f5cf6c7514fe9d");
}

TEST(StoredKey, CreateWallet) {
    const auto privateKey = parse_hex("3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266");
    const auto key = StoredKey::createWithPrivateKey("name", gPassword, privateKey);
    const Data decrypted = key.payload.decrypt(gPassword).get();

    EXPECT_EQ(hex(decrypted), hex(privateKey));
}

TEST(StoredKey, CreateAccounts) {
    string mnemonicPhrase = "team engine square letter hero song dizzy scrub tornado fabric divert saddle";
    auto key = StoredKey::createWithMnemonic("name", gPassword, mnemonicPhrase, TWStoredKeyEncryptionLevelDefault);
    const auto wallet = key.wallet(gPassword);

    EXPECT_EQ(key.account(TWCoinTypeEthereum, &wallet)->address, "0x494f60cb6Ac2c8F5E1393aD9FdBdF4Ad589507F7");
    EXPECT_EQ(key.account(TWCoinTypeEthereum, &wallet)->publicKey, "04cc32a479080d83fdcf69966713f0aad1bc1dc3ecf873b034894e84259841bc1c9b122717803e68905220ff54952d3f5ea2ab2698ca31f843addf94ae73fae9fd");
    EXPECT_EQ(key.account(TWCoinTypeEthereum, &wallet)->extendedPublicKey, "");

    EXPECT_EQ(key.account(coinTypeBc, &wallet)->address, "bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny");
    EXPECT_EQ(key.account(coinTypeBc, &wallet)->publicKey, "02df6fc590ab3101bbe0bb5765cbaeab9b5dcfe09ac9315d707047cbd13bc7e006");
    EXPECT_EQ(key.account(coinTypeBc, &wallet)->extendedPublicKey, "zpub6qbsWdbcKW9sC6shTKK4VEhfWvDCoWpfLnnVfYKHLHt31wKYUwH3aFDz4WLjZvjHZ5W4qVEyk37cRwzTbfrrT1Gnu8SgXawASnkdQ994atn");
}

TEST(StoredKey, CreateAccountsAes256) {
    string mnemonicPhrase = "team engine square letter hero song dizzy scrub tornado fabric divert saddle";
    auto key = StoredKey::createWithMnemonic("name", gPassword, mnemonicPhrase, TWStoredKeyEncryptionLevelDefault, TWStoredKeyEncryptionAes256Ctr);
    auto header = key.payload;
    const auto wallet = key.wallet(gPassword);

    EXPECT_EQ(header.params.cipher(), "aes-256-ctr");
    EXPECT_EQ(key.account(TWCoinTypeEthereum, &wallet)->address, "0x494f60cb6Ac2c8F5E1393aD9FdBdF4Ad589507F7");
    EXPECT_EQ(key.account(TWCoinTypeEthereum, &wallet)->publicKey, "04cc32a479080d83fdcf69966713f0aad1bc1dc3ecf873b034894e84259841bc1c9b122717803e68905220ff54952d3f5ea2ab2698ca31f843addf94ae73fae9fd");
    EXPECT_EQ(key.account(TWCoinTypeEthereum, &wallet)->extendedPublicKey, "");

    EXPECT_EQ(key.account(coinTypeBc, &wallet)->address, "bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny");
    EXPECT_EQ(key.account(coinTypeBc, &wallet)->publicKey, "02df6fc590ab3101bbe0bb5765cbaeab9b5dcfe09ac9315d707047cbd13bc7e006");
    EXPECT_EQ(key.account(coinTypeBc, &wallet)->extendedPublicKey, "zpub6qbsWdbcKW9sC6shTKK4VEhfWvDCoWpfLnnVfYKHLHt31wKYUwH3aFDz4WLjZvjHZ5W4qVEyk37cRwzTbfrrT1Gnu8SgXawASnkdQ994atn");
}

TEST(StoredKey, DecodingEthereumAddress) {
    const auto key = StoredKey::load(testDataPath("key.json"));

    EXPECT_EQ(key.accounts[0].address, "0x008AeEda4D805471dF9b2A5B0f38A0C3bCBA786b");
}

TEST(StoredKey, DecodingBitcoinAddress) {
    const auto key = StoredKey::load(testDataPath("key_bitcoin.json"));

    EXPECT_EQ(key.accounts[0].address, "3PWazDi9n1Hfyq9gXFxDxzADNL8RNYyK2y");
}

TEST(StoredKey, RemoveAccount) {
    auto key = StoredKey::load(testDataPath("legacy-mnemonic.json"));
    EXPECT_EQ(key.accounts.size(), 2ul);
    key.removeAccount(TWCoinTypeEthereum);
    EXPECT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].coin, coinTypeBc);
}

TEST(StoredKey, FixScryptWithEmptySaltAes256Ctr) {
    auto key = StoredKey::load(testDataPath("scrypt-empty-salt-aes-256-ctr.json"));

    // Capture pre-fix state.
    ASSERT_TRUE(key.id.has_value());
    EXPECT_EQ(key.id.value(), "a1357f23-333f-4efb-99ab-ec212c275810");
    EXPECT_EQ(key.name, "name");
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);
    ASSERT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].address, "TMdz5HbKCqU1y5M9o5KW9yf1SZCLsLzHiU");
    EXPECT_EQ(key.accounts[0].coin, TWCoinTypeTron);

    const auto jsonBefore = key.json();
    EXPECT_EQ(jsonBefore["crypto"]["cipher"], "aes-256-ctr");
    const auto saltBefore = jsonBefore["crypto"]["kdfparams"]["salt"].get<std::string>();
    const auto macBefore  = jsonBefore["crypto"]["mac"].get<std::string>();
    const auto ctBefore   = jsonBefore["crypto"]["ciphertext"].get<std::string>();
    const auto ivBefore   = jsonBefore["crypto"]["cipherparams"]["iv"].get<std::string>();
    EXPECT_EQ(saltBefore, "");

    key.fixEncryption(gPassword);

    // id, name, type, accounts, and cipher must be unchanged.
    ASSERT_TRUE(key.id.has_value());
    EXPECT_EQ(key.id.value(), "a1357f23-333f-4efb-99ab-ec212c275810");
    EXPECT_EQ(key.name, "name");
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);
    ASSERT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].address, "TMdz5HbKCqU1y5M9o5KW9yf1SZCLsLzHiU");
    EXPECT_EQ(key.accounts[0].coin, TWCoinTypeTron);
    const auto jsonAfter = key.json();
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
    const Data decrypted = key.payload.decrypt(gPassword).get();
    EXPECT_EQ(string(decrypted.begin(), decrypted.end()), string(gMnemonic));
}

TEST(StoredKey, FixScryptWithEmptySaltWithEncodedPrivateKey) {
    const auto privateKeyHex = "3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266";
    auto key = StoredKey::load(testDataPath("scrypt-empty-salt-encoded-private-key.json"));

    // Capture pre-fix state for both crypto sections.
    ASSERT_TRUE(key.id.has_value());
    EXPECT_EQ(key.id.value(), "125a7e09-6671-4c15-8691-46e9095a78d6");
    EXPECT_EQ(key.name, "name");
    EXPECT_EQ(key.type, StoredKeyType::privateKey);
    ASSERT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].address, "bc1q375sq4kl2nv0mlmup3vm8znn4eqwu7mt6hkwhr");
    EXPECT_EQ(key.accounts[0].coin, TWCoinTypeBitcoin);

    const auto jsonBefore = key.json();
    EXPECT_EQ(jsonBefore["crypto"]["cipher"], "aes-128-ctr");
    const auto saltBefore   = jsonBefore["crypto"]["kdfparams"]["salt"].get<std::string>();
    const auto macBefore    = jsonBefore["crypto"]["mac"].get<std::string>();
    const auto ctBefore     = jsonBefore["crypto"]["ciphertext"].get<std::string>();
    const auto ivBefore     = jsonBefore["crypto"]["cipherparams"]["iv"].get<std::string>();
    EXPECT_EQ(saltBefore, "");

    ASSERT_TRUE(jsonBefore.count("encodedCrypto") != 0);
    EXPECT_EQ(jsonBefore["encodedCrypto"]["cipher"], "aes-128-ctr");
    const auto encSaltBefore = jsonBefore["encodedCrypto"]["kdfparams"]["salt"].get<std::string>();
    const auto encMacBefore  = jsonBefore["encodedCrypto"]["mac"].get<std::string>();
    const auto encCtBefore   = jsonBefore["encodedCrypto"]["ciphertext"].get<std::string>();
    const auto encIvBefore   = jsonBefore["encodedCrypto"]["cipherparams"]["iv"].get<std::string>();
    EXPECT_EQ(encSaltBefore, "");

    key.fixEncryption(gPassword);

    // id, name, type, accounts, and cipher must be unchanged.
    ASSERT_TRUE(key.id.has_value());
    EXPECT_EQ(key.id.value(), "125a7e09-6671-4c15-8691-46e9095a78d6");
    EXPECT_EQ(key.name, "name");
    EXPECT_EQ(key.type, StoredKeyType::privateKey);
    ASSERT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].address, "bc1q375sq4kl2nv0mlmup3vm8znn4eqwu7mt6hkwhr");
    EXPECT_EQ(key.accounts[0].coin, TWCoinTypeBitcoin);

    const auto jsonAfter = key.json();
    EXPECT_EQ(jsonAfter["crypto"]["cipher"], "aes-128-ctr");

    // crypto: salt must now be 32 bytes (64 hex chars); mac, ciphertext, and IV must have changed.
    const auto saltAfter = jsonAfter["crypto"]["kdfparams"]["salt"].get<std::string>();
    EXPECT_EQ(saltAfter.size(), 64ul);
    EXPECT_NE(saltAfter, saltBefore);
    EXPECT_EQ(jsonAfter["crypto"]["kdfparams"]["n"], 16384);
    EXPECT_EQ(jsonAfter["crypto"]["kdfparams"]["r"], 8);
    EXPECT_EQ(jsonAfter["crypto"]["kdfparams"]["p"], 4);
    EXPECT_EQ(jsonAfter["crypto"]["kdfparams"]["dklen"], 32);
    EXPECT_NE(jsonAfter["crypto"]["mac"].get<std::string>(), macBefore);
    EXPECT_NE(jsonAfter["crypto"]["ciphertext"].get<std::string>(), ctBefore);
    EXPECT_NE(jsonAfter["crypto"]["cipherparams"]["iv"].get<std::string>(), ivBefore);

    // encodedCrypto: same invariants.
    ASSERT_TRUE(jsonAfter.count("encodedCrypto") != 0);
    EXPECT_EQ(jsonAfter["encodedCrypto"]["cipher"], "aes-128-ctr");
    const auto encSaltAfter = jsonAfter["encodedCrypto"]["kdfparams"]["salt"].get<std::string>();
    EXPECT_EQ(encSaltAfter.size(), 64ul);
    EXPECT_NE(encSaltAfter, encSaltBefore);
    EXPECT_EQ(jsonAfter["encodedCrypto"]["kdfparams"]["n"], 16384);
    EXPECT_EQ(jsonAfter["encodedCrypto"]["kdfparams"]["r"], 8);
    EXPECT_EQ(jsonAfter["encodedCrypto"]["kdfparams"]["p"], 4);
    EXPECT_EQ(jsonAfter["encodedCrypto"]["kdfparams"]["dklen"], 32);
    EXPECT_NE(jsonAfter["encodedCrypto"]["mac"].get<std::string>(), encMacBefore);
    EXPECT_NE(jsonAfter["encodedCrypto"]["ciphertext"].get<std::string>(), encCtBefore);
    EXPECT_NE(jsonAfter["encodedCrypto"]["cipherparams"]["iv"].get<std::string>(), encIvBefore);

    // Both payloads must decrypt to the same private key after re-encryption.
    const Data decryptedKey = key.payload.decrypt(gPassword).get();
    EXPECT_EQ(hex(decryptedKey), privateKeyHex);

    ASSERT_TRUE(key.encodedPayload.has_value());
    const Data decryptedEncoded = key.encodedPayload->decrypt(gPassword).get();
    EXPECT_EQ(string(decryptedEncoded.begin(), decryptedEncoded.end()), privateKeyHex);
}

TEST(StoredKey, FixScryptWithValidParams) {
    auto key = StoredKey::load(testDataPath("legacy-mnemonic.json"));

    const Data dataBefore = key.payload.decrypt(gPassword).get();
    const auto mnemonicBefore = string(dataBefore.begin(), dataBefore.end());

    const auto jsonBefore = key.json();

    key.fixEncryption(gPassword);

    // The full JSON representation must be identical — fixEncryption must be a no-op for valid params.
    EXPECT_EQ(key.json(), jsonBefore);

    // The mnemonic must still decrypt to the same value.
    const Data dataAfter = key.payload.decrypt(gPassword).get();
    const auto mnemonicAfter = string(dataAfter.begin(), dataAfter.end());
    EXPECT_EQ(mnemonicAfter, mnemonicBefore);
}

TEST(StoredKey, FixPBKDF2WithEmptySalt) {
    auto key = StoredKey::load(testDataPath("pbkdf2-empty-salt.json"));

    EXPECT_FALSE(key.id.has_value());
    EXPECT_EQ(key.name, "name");
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);
    ASSERT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].coin, TWCoinTypeSmartChain);
    EXPECT_EQ(key.accounts[0].derivationPath.string(), "m/44'/60'/0'/0/0");

    const auto jsonBefore = key.json();
    EXPECT_EQ(jsonBefore["crypto"]["kdfparams"]["salt"].get<std::string>(), "");
    EXPECT_EQ(jsonBefore["crypto"]["ciphertext"].get<std::string>(), "dc6ea8644326bd86f1cbc102578b44e7645a66a1eb700334e9a819df05ee26ac410be4a9e3fd2f151849555da9b23bcc3b598e62dab23d2e8d431d29a9a4eefbb7d500c14497b67a9577e4f7");

    const Data dataBefore = key.payload.decrypt(gPassword).get();
    const auto mnemonicBefore = string(dataBefore.begin(), dataBefore.end());

    // fixEncryption is a no-op for PBKDF2 — re-encryption is not supported.
    key.fixEncryption(gPassword);

    // The full JSON representation must be identical — no field may have changed.
    EXPECT_EQ(key.json(), jsonBefore);

    const Data dataAfter = key.payload.decrypt(gPassword).get();
    const auto mnemonicAfter = string(dataAfter.begin(), dataAfter.end());
    EXPECT_EQ(mnemonicAfter, mnemonicBefore);
}

TEST(StoredKey, MissingAddressFix) {
    auto key = StoredKey::load(testDataPath("missing-address.json"));
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);

    const auto wallet = key.wallet(gPassword);
    EXPECT_EQ(wallet.getMnemonic(), "ripple scissors kick mammal hire column oak again sun offer wealth tomorrow wagon turn fatal");
    EXPECT_TRUE(Mnemonic::isValid(wallet.getMnemonic()));

    EXPECT_EQ(key.account(TWCoinTypeBitcoin)->address, "");
    EXPECT_EQ(key.account(TWCoinTypeEthereum)->address, "");

    key.fixAddresses(gPassword);

    EXPECT_EQ(key.account(TWCoinTypeEthereum, nullptr)->address, "0xA3Dcd899C0f3832DFDFed9479a9d828c6A4EB2A7");
    EXPECT_EQ(key.account(TWCoinTypeEthereum, nullptr)->publicKey, "0448a9ffac8022f1c7eb5253746e24d11d9b6b2737c0aecd48335feabb95a179916b1f3a97bed6740a85a2d11c663d38566acfb08af48a47ce0c835c65c9b23d0d");
    EXPECT_EQ(key.account(coinTypeBc, nullptr)->address, "bc1qpsp72plnsqe6e2dvtsetxtww2cz36ztmfxghpd");
    EXPECT_EQ(key.account(coinTypeBc, nullptr)->publicKey, "02df9ef2a7a5552765178b181e1e1afdefc7849985c7dfe9647706dd4fa40df6ac");
}

TEST(StoredKey, MissingAddressReadd) {
    auto key = StoredKey::load(testDataPath("missing-address.json"));
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);

    const auto wallet = key.wallet(gPassword);
    EXPECT_EQ(wallet.getMnemonic(), "ripple scissors kick mammal hire column oak again sun offer wealth tomorrow wagon turn fatal");
    EXPECT_TRUE(Mnemonic::isValid(wallet.getMnemonic()));

    EXPECT_EQ(key.account(TWCoinTypeBitcoin)->address, "");
    EXPECT_EQ(key.account(TWCoinTypeEthereum)->address, "");

    // get accounts, this will also fill addresses as they are empty
    const auto btcAccount = key.account(TWCoinTypeBitcoin, &wallet);
    const auto ethAccount = key.account(TWCoinTypeEthereum, &wallet);

    EXPECT_TRUE(btcAccount.has_value());
    EXPECT_EQ(btcAccount->address, "bc1qpsp72plnsqe6e2dvtsetxtww2cz36ztmfxghpd");
    EXPECT_TRUE(ethAccount.has_value());
    EXPECT_EQ(ethAccount->address, "0xA3Dcd899C0f3832DFDFed9479a9d828c6A4EB2A7");
}

TEST(StoredKey, EtherWalletAddressNo0x) {
    auto key = StoredKey::load(testDataPath("ethereum-wallet-address-no-0x.json"));
    key.fixAddresses(TW::data("15748c4e3dca6ae2110535576ab0c398cb79d985707c68ee6c9f9df9d421dd53"));
    const auto account = key.account(TWCoinTypeEthereum, nullptr);
    EXPECT_EQ(account->address, "0xAc1ec44E4f0ca7D172B7803f6836De87Fb72b309");
    EXPECT_EQ(account->publicKey, "0499c6f51ad6f98c9c583f8e92bb7758ab2ca9a04110c0a1126ec43e5453d196c166b489a4b7c491e7688e6ebea3a71fc3a1a48d60f98d5ce84c93b65e423fde91");
}

TEST(StoredKey, CreateMinimalEncryptionParameters) {
    const auto key = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelMinimal);
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);
    const Data mnemo2Data = key.payload.decrypt(gPassword).get();
    EXPECT_EQ(string(mnemo2Data.begin(), mnemo2Data.end()), string(gMnemonic));
    EXPECT_EQ(key.accounts.size(), 0ul);
    EXPECT_EQ(key.wallet(gPassword).getMnemonic(), string(gMnemonic));

    const auto json = key.json();

    EXPECT_EQ(json["crypto"]["kdf"], "scrypt");
    EXPECT_EQ(json["crypto"]["kdfparams"]["n"], 4096);
    EXPECT_EQ(json["crypto"]["kdfparams"]["salt"].get<std::string>().size(), 64ul);

    // load it back
    const auto key2 = StoredKey::createWithJson(json);
    EXPECT_EQ(key2.wallet(gPassword).getMnemonic(), string(gMnemonic));
}

TEST(StoredKey, CreateWeakEncryptionParameters) {
    const auto key = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelWeak);
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);
    const Data mnemo2Data = key.payload.decrypt(gPassword).get();
    EXPECT_EQ(string(mnemo2Data.begin(), mnemo2Data.end()), string(gMnemonic));
    EXPECT_EQ(key.accounts.size(), 0ul);
    EXPECT_EQ(key.wallet(gPassword).getMnemonic(), string(gMnemonic));

    const auto json = key.json();

    EXPECT_EQ(json["crypto"]["kdf"], "scrypt");
    EXPECT_EQ(json["crypto"]["kdfparams"]["n"], 16384);
    EXPECT_EQ(json["crypto"]["kdfparams"]["salt"].get<std::string>().size(), 64ul);

    // load it back
    const auto key2 = StoredKey::createWithJson(json);
    EXPECT_EQ(key2.wallet(gPassword).getMnemonic(), string(gMnemonic));
}

TEST(StoredKey, CreateStandardEncryptionParameters) {
    const auto key = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelStandard);
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);
    const Data mnemo2Data = key.payload.decrypt(gPassword).get();
    EXPECT_EQ(string(mnemo2Data.begin(), mnemo2Data.end()), string(gMnemonic));
    EXPECT_EQ(key.accounts.size(), 0ul);
    EXPECT_EQ(key.wallet(gPassword).getMnemonic(), string(gMnemonic));

    const auto json = key.json();

    EXPECT_EQ(json["crypto"]["kdf"], "scrypt");
    EXPECT_EQ(json["crypto"]["kdfparams"]["n"], 262144);
    EXPECT_EQ(json["crypto"]["kdfparams"]["salt"].get<std::string>().size(), 64ul);

    // load it back
    const auto key2 = StoredKey::createWithJson(json);
    EXPECT_EQ(key2.wallet(gPassword).getMnemonic(), string(gMnemonic));
}

TEST(StoredKey, CreateEncryptionParametersRandomSalt) {
    const auto key1 = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelStandard);
    const auto salt1 = parse_hex(key1.json()["crypto"]["kdfparams"]["salt"]);

    const auto key2 = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelStandard);
    const auto salt2 = parse_hex(key2.json()["crypto"]["kdfparams"]["salt"]);

    EXPECT_NE(salt1, salt2) << "salt must be random on every StoredKey creation";
}

TEST(StoredKey, CreateMultiAccounts) { // Multiple accounts from the same wallet
    auto key = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelDefault);
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);
    const Data mnemo2Data = key.payload.decrypt(gPassword).get();
    EXPECT_EQ(string(mnemo2Data.begin(), mnemo2Data.end()), string(gMnemonic));
    EXPECT_EQ(key.wallet(gPassword).getMnemonic(), string(gMnemonic));
    EXPECT_EQ(key.accounts.size(), 0ul);

    const auto expectedBtc1 = "bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny";
    const auto expectedBtc2 = "1NyRyFewhZcWMa9XCj3bBxSXPXyoSg8dKz";
    const auto expectedSol1 = "HiipoCKL8hX2RVmJTz3vaLy34hS2zLhWWMkUWtw85TmZ";
    const auto wallet = key.wallet(gPassword);
    auto expectedAccounts = 0ul;

    { // Create default Bitcoin account
        const auto coin = TWCoinTypeBitcoin;

        const auto btc1 = key.account(coin, &wallet);

        EXPECT_TRUE(btc1.has_value());
        EXPECT_EQ(btc1->address, expectedBtc1);
        EXPECT_EQ(btc1->derivationPath.string(), "m/84'/0'/0'/0/0");
        EXPECT_EQ(btc1->extendedPublicKey, "zpub6qbsWdbcKW9sC6shTKK4VEhfWvDCoWpfLnnVfYKHLHt31wKYUwH3aFDz4WLjZvjHZ5W4qVEyk37cRwzTbfrrT1Gnu8SgXawASnkdQ994atn");
        EXPECT_EQ(key.accounts.size(), ++expectedAccounts);
        EXPECT_EQ(key.accounts[expectedAccounts - 1].address, expectedBtc1);
        EXPECT_EQ(key.account(coin)->address, expectedBtc1);
        EXPECT_EQ(key.getAccounts(coin).size(), 1ul);
        EXPECT_EQ(key.getAccounts(coin)[0].address, expectedBtc1);
    }
    { // Create default Solana account
        const auto coin = TWCoinTypeSolana;

        const auto sol1 = key.account(coin, &wallet);

        EXPECT_TRUE(sol1.has_value());
        EXPECT_EQ(sol1->address, expectedSol1);
        EXPECT_EQ(sol1->derivationPath.string(), "m/44'/501'/0'");
        EXPECT_EQ(key.accounts.size(), ++expectedAccounts);
        EXPECT_EQ(key.accounts[expectedAccounts - 1].address, expectedSol1);
        EXPECT_EQ(key.account(coin)->address, expectedSol1);
        EXPECT_EQ(key.getAccounts(coin).size(), 1ul);
        EXPECT_EQ(key.getAccounts(coin)[0].address, expectedSol1);
    }
    { // Create alternative P2PK Bitcoin account (different address format)
        const auto coin = TWCoinTypeBitcoin;

        const auto btc2 = key.account(coin, TWDerivationBitcoinLegacy, wallet);

        EXPECT_EQ(btc2.address, expectedBtc2);
        EXPECT_EQ(btc2.derivationPath.string(), "m/44'/0'/0'/0/0");
        EXPECT_EQ(btc2.extendedPublicKey, "xpub6CR52eaUuVb4kXAVyHC2i5ZuqJ37oWNPZFtjXaazFPXZD45DwWBYEBLdrF7fmCR9pgBuCA9Q57zZfyJjDUBDNtWkhWuGHNYKLgDHpqrHsxV");
        EXPECT_EQ(key.accounts.size(), ++expectedAccounts);
        EXPECT_EQ(key.accounts[expectedAccounts - 1].address, expectedBtc2);
        EXPECT_EQ(key.account(coin)->address, expectedBtc1);
        EXPECT_EQ(key.account(coin, TWDerivationBitcoinLegacy, wallet).address, expectedBtc2);
        EXPECT_EQ(key.getAccounts(coin).size(), 2ul);
        EXPECT_EQ(key.getAccounts(coin)[0].address, expectedBtc1);
        EXPECT_EQ(key.getAccounts(coin)[1].address, expectedBtc2);
    }
    { // Create alternative Solana account with non-default derivation path (different derivation path and address)
        const auto coin = TWCoinTypeSolana;

        const auto sol2 = key.account(coin, TWDerivationSolanaSolana, wallet);

        const auto expectedSol2 = "CgWJeEWkiYqosy1ba7a3wn9HAQuHyK48xs3LM4SSDc1C";
        EXPECT_EQ(sol2.address, expectedSol2);
        EXPECT_EQ(sol2.derivationPath.string(), "m/44'/501'/0'/0'");
        EXPECT_EQ(key.accounts.size(), ++expectedAccounts);
        EXPECT_EQ(key.accounts[expectedAccounts - 1].address, expectedSol2);
        // Now we have 2 Solana addresses, 1st is returned here
        EXPECT_EQ(key.account(coin)->address, expectedSol1);
        EXPECT_EQ(key.account(coin, TWDerivationSolanaSolana, wallet).address, expectedSol2);
        EXPECT_EQ(key.getAccounts(coin).size(), 2ul);
        EXPECT_EQ(key.getAccounts(coin)[0].address, expectedSol1);
        EXPECT_EQ(key.getAccounts(coin)[1].address, expectedSol2);
    }
    { // Create CUSTOM account with alternative Bitcoin address. Note: this is not recommended.
        const auto coin = TWCoinTypeBitcoin;
        const auto customPath = DerivationPath("m/44'/2'/0'/0/0");
        const auto btcPrivateKey = wallet.getKey(coin, customPath);
        EXPECT_NE(TW::deriveAddress(coin, btcPrivateKey), expectedBtc1);
        const auto btcPublicKey = btcPrivateKey.getPublicKey(TWPublicKeyTypeSECP256k1);
        const auto p2pkhBtcAddress = Bitcoin::Address(btcPublicKey, TWCoinTypeP2pkhPrefix(coin)).string();
        const auto expectedBtc3 = "1C43YUWSYTgaoBEsRffAkzF6HruJegEqP5";
        EXPECT_EQ(p2pkhBtcAddress, expectedBtc3);
        const auto extendedPublicKey = wallet.getExtendedPublicKey(TW::purpose(coin), coin, TWHDVersionZPUB).value();
        EXPECT_EQ(extendedPublicKey, "zpub6qbsWdbcKW9sC6shTKK4VEhfWvDCoWpfLnnVfYKHLHt31wKYUwH3aFDz4WLjZvjHZ5W4qVEyk37cRwzTbfrrT1Gnu8SgXawASnkdQ994atn");

        key.addAccount(p2pkhBtcAddress, coin, TWDerivationCustom, customPath, hex(btcPublicKey.bytes), extendedPublicKey);

        EXPECT_EQ(key.accounts.size(), ++expectedAccounts);
        EXPECT_EQ(key.accounts[expectedAccounts - 1].address, expectedBtc3);
        // Now we have 2 Bitcoin addresses, 1st is returned here
        EXPECT_EQ(key.account(coin)->address, expectedBtc1);
        EXPECT_EQ(key.getAccounts(coin).size(), 3ul);
        EXPECT_EQ(key.getAccounts(coin)[0].address, expectedBtc1);
        EXPECT_EQ(key.getAccounts(coin)[1].address, expectedBtc2);
        EXPECT_EQ(key.getAccounts(coin)[2].address, expectedBtc3);
        EXPECT_EQ(key.getAccounts(coin)[2].derivationPath.string(), "m/44'/2'/0'/0/0");
    }

    { // Create Pactus Accounts
        const auto coin = TWCoinTypePactus;

        const auto pactusMainnet = key.account(coin, TWDerivationPactusMainnet, wallet);
        const auto pactusTestnet = key.account(coin, TWDerivationPactusTestnet, wallet);

        const auto expectedMainnetAddr = "pc1rzuswvfwde5hleqfemvpz4swlh6uud6nkukumdu";
        const auto expectedTestnetAddr = "tpc1rxs9tperv58gvfwpn0vj5na7vrcffml40j2v6r9";

        EXPECT_EQ(pactusMainnet.address, expectedMainnetAddr);
        EXPECT_EQ(pactusTestnet.address, expectedTestnetAddr);

        EXPECT_EQ(pactusMainnet.derivationPath.string(), "m/44'/21888'/3'/0'");
        EXPECT_EQ(pactusTestnet.derivationPath.string(), "m/44'/21777'/3'/0'");

        expectedAccounts += 2;
        EXPECT_EQ(key.accounts.size(), expectedAccounts);

        EXPECT_EQ(key.account(coin)->address, expectedMainnetAddr);
        EXPECT_EQ(key.account(coin, TWDerivationPactusMainnet, wallet).address, expectedMainnetAddr);
        EXPECT_EQ(key.getAccounts(coin).size(), 2ul);
        EXPECT_EQ(key.getAccounts(coin)[0].address, expectedMainnetAddr);
        EXPECT_EQ(key.getAccounts(coin)[1].address, expectedTestnetAddr);
    }
}

TEST(StoredKey, CreateWithEncodedPrivateKeyAddDefaultAddress) {
    // Use a hex-encoded private key
    const auto privateKeyHex = "3a1076bf45ab87712ad64ccb3b10217737f7faacbf2872e88fdd9a537d8fe266";
    auto key = StoredKey::createWithEncodedPrivateKeyAddDefaultAddress("name", gPassword, coinTypeBc, privateKeyHex);

    EXPECT_EQ(key.type, StoredKeyType::privateKey);
    EXPECT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].coin, coinTypeBc);
    EXPECT_EQ(key.accounts[0].address, "bc1q375sq4kl2nv0mlmup3vm8znn4eqwu7mt6hkwhr");

    // Verify that the raw private key bytes can be decrypted from `payload`
    const Data decryptedKey = key.payload.decrypt(gPassword).get();
    EXPECT_EQ(hex(decryptedKey), privateKeyHex);

    // Verify that the encoded private key string can be decrypted from `encodedPayload`
    ASSERT_TRUE(key.encodedPayload.has_value());
    const Data decryptedEncoded = key.encodedPayload->decrypt(gPassword).get();
    EXPECT_EQ(string(decryptedEncoded.begin(), decryptedEncoded.end()), privateKeyHex);

    // Validate the JSON structure
    const auto json = key.json();
    EXPECT_EQ(json["name"], "name");
    EXPECT_EQ(json["type"], "private-key");
    EXPECT_EQ(json["version"], 3);
    EXPECT_TRUE(json.count("encodedCrypto") != 0);

    // Retrieve iv and salt from `crypto` (payload) and `encodedCrypto` (encodedPayload)
    const auto payloadIv   = json["crypto"]["cipherparams"]["iv"].get<std::string>();
    const auto payloadSalt = json["crypto"]["kdfparams"]["salt"].get<std::string>();

    const auto encodedIv   = json["encodedCrypto"]["cipherparams"]["iv"].get<std::string>();
    const auto encodedSalt = json["encodedCrypto"]["kdfparams"]["salt"].get<std::string>();

    // iv and salt must be non-empty hex strings
    EXPECT_EQ(payloadIv.size(), 32ul);   // 16 bytes as hex
    EXPECT_EQ(payloadSalt.size(), 64ul); // 32 bytes as hex
    EXPECT_EQ(encodedIv.size(), 32ul);
    EXPECT_EQ(encodedSalt.size(), 64ul);

    // iv and salt must differ between `payload` and `encodedPayload`
    EXPECT_NE(payloadIv, encodedIv);
    EXPECT_NE(payloadSalt, encodedSalt);
}

TEST(StoredKey, CreateWithMnemonicAlternativeDerivation) {
    const auto coin = TWCoinTypeSolana;
    auto key = StoredKey::createWithMnemonicAddDefaultAddress("name", gPassword, gMnemonic, coin);
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);

    ASSERT_EQ(key.accounts.size(), 1ul);
    EXPECT_EQ(key.accounts[0].coin, coin);
    EXPECT_EQ(key.accounts[0].address, "HiipoCKL8hX2RVmJTz3vaLy34hS2zLhWWMkUWtw85TmZ");
    EXPECT_EQ(key.accounts[0].publicKey, "f86b18399096c8134dd185f1e72dd7e26528772a2a998abfd81c5f8c547223d0");
    EXPECT_EQ(hex(key.privateKey(coin, gPassword).bytes), "d81b5c525979e487736b69cb84ed8331559de17294f38491b304555c26687e83");
    EXPECT_EQ(hex(key.privateKey(coin, TWDerivationDefault, gPassword).bytes), "d81b5c525979e487736b69cb84ed8331559de17294f38491b304555c26687e83");
    ASSERT_EQ(key.accounts.size(), 1ul);

    // alternative derivation, different keys
    EXPECT_EQ(hex(key.privateKey(coin, TWDerivationSolanaSolana, gPassword).bytes), "d49a5fa7f77593534c7afd2ba8dc8e9d8b007bc6ec65fe8df25ffe6fafc57151");

    ASSERT_EQ(key.accounts.size(), 2ul);
    EXPECT_EQ(key.accounts[1].coin, coin);
    EXPECT_EQ(key.accounts[1].address, "CgWJeEWkiYqosy1ba7a3wn9HAQuHyK48xs3LM4SSDc1C");
    EXPECT_EQ(key.accounts[1].publicKey, "ad8f57924dce62f9040f93b4f6ce3c3d39afde7e29bcb4013dad59db7913c4c7");
    EXPECT_EQ(hex(key.privateKey(coin, TWDerivationSolanaSolana, gPassword).bytes), "d49a5fa7f77593534c7afd2ba8dc8e9d8b007bc6ec65fe8df25ffe6fafc57151");
}

TEST(StoredKey, LoadScryptWithEmptySalt) {
    const auto path = testDataPath("scrypt-empty-salt.json");
    auto key = StoredKey::load(path);
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);

    // Decrypt mnemonic
    const Data mnemo2Data = key.payload.decrypt(gPassword).get();
    EXPECT_EQ(string(mnemo2Data.begin(), mnemo2Data.end()), string(gMnemonic));

    // JSON representation
    const auto json = key.json();
    ASSERT_TRUE(json["crypto"].is_object());
    ASSERT_TRUE(json["crypto"].contains("kdfparams"));

    const auto& kdfparams = json["crypto"]["kdfparams"];
    ASSERT_TRUE(kdfparams.is_object());
    // Salt must be present and empty
    ASSERT_TRUE(kdfparams.contains("salt"));
    EXPECT_EQ(kdfparams["salt"].get<std::string>(), "");
}

TEST(StoredKey, LoadScryptWithoutSalt) {
    const auto path = testDataPath("scrypt-without-salt.json");
    auto key = StoredKey::load(path);
    EXPECT_EQ(key.type, StoredKeyType::mnemonicPhrase);

    // Decrypt mnemonic
    const Data mnemo2Data = key.payload.decrypt(gPassword).get();
    EXPECT_EQ(string(mnemo2Data.begin(), mnemo2Data.end()), string(gMnemonic));

    // JSON representation
    const auto json = key.json();
    ASSERT_TRUE(json["crypto"].is_object());
    ASSERT_TRUE(json["crypto"].contains("kdfparams"));

    const auto& kdfparams = json["crypto"]["kdfparams"];
    ASSERT_TRUE(kdfparams.is_object());
    // Salt must be present and empty
    ASSERT_TRUE(kdfparams.contains("salt"));
    EXPECT_EQ(kdfparams["salt"].get<std::string>(), "");
}

TEST(StoredKey, BackwardCompatibility) {
    const auto dir = testDataPath("BackwardCompatibility");
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        SCOPED_TRACE(entry.path().filename().string());

        const auto key = StoredKey::load(entry.path().string());
        ASSERT_EQ(key.type, StoredKeyType::mnemonicPhrase);

        const Data decrypted = key.payload.decrypt(gPassword).get();
        EXPECT_EQ(string(decrypted.begin(), decrypted.end()), string(gMnemonic));
    }
}

TEST(StoredKey, ParseMissingFields) {
    // Load a valid key as the base JSON, then erase fields one by one to
    // verify each missing field is caught during parsing.
    const auto baseJson = StoredKey::load(testDataPath("wallet.json")).json();

    // Missing iv inside cipherparams → std::invalid_argument("Missing iv")
    {
        auto j = baseJson;
        j["crypto"]["cipherparams"].erase("iv");
        EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
    }
    // Missing cipher → std::invalid_argument("Missing cipher")
    {
        auto j = baseJson;
        j["crypto"].erase("cipher");
        EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
    }
    // Missing kdf → std::invalid_argument("Missing kdf")
    {
        auto j = baseJson;
        j["crypto"].erase("kdf");
        EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
    }
    // Missing cipherparams object → nlohmann::json::out_of_range (const [] access)
    {
        auto j = baseJson;
        j["crypto"].erase("cipherparams");
        EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
    }
    // Missing kdfparams object → nlohmann::json::out_of_range (const [] access)
    {
        auto j = baseJson;
        j["crypto"].erase("kdfparams");
        EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
    }
    // Missing individual scrypt params → std::invalid_argument("Missing required scrypt parameters n, p, r, or dklen")
    for (const auto* param : {"dklen", "n", "p", "r"}) {
        SCOPED_TRACE(param);
        auto j = baseJson;
        j["crypto"]["kdfparams"].erase(param);
        EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
    }
    // Missing ciphertext → nlohmann::json::out_of_range (const [] access on absent key)
    {
        auto j = baseJson;
        j["crypto"].erase("ciphertext");
        EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
    }
    // Missing mac → nlohmann::json::out_of_range (const [] access on absent key)
    {
        auto j = baseJson;
        j["crypto"].erase("mac");
        EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
    }
}


namespace {

std::optional<ScryptValidationError> validationErrorOf(uint32_t n, uint32_t r, uint32_t p) {
    ScryptParameters params; // random salt, dklen 32
    params.n = n;
    params.r = r;
    params.p = p;
    return params.validate();
}

void expectValidationError(uint32_t n, uint32_t r, uint32_t p, ScryptValidationError expected) {
    const auto err = validationErrorOf(n, r, p);
    ASSERT_TRUE(err.has_value()) << "n=" << n << " r=" << r << " p=" << p << " unexpectedly valid";
    EXPECT_EQ(static_cast<int>(*err), static_cast<int>(expected)) << "got: " << toString(*err);
}

} // namespace

TEST(StoredKey, ValidateLogNAgainstR) {
    // RFC 7914 requires log2(n) < 16r. Legacy geth-style wallets (N=262144, r=1 → log2(n)=18) violate
    // it, so the bound is relaxed to 19r, mirroring tw_crypto's Rust scrypt (#4463), which the C++
    // keystore never reaches because it calls trezor-crypto directly.
    EXPECT_FALSE(validationErrorOf(1u << 18, 1, 8).has_value()); // the legacy shape: 18 < 19
    expectValidationError(1u << 19, 1, 8, ScryptValidationError::invalidCostFactorForR); // 19 >= 19
    expectValidationError(1u << 20, 1, 1, ScryptValidationError::invalidCostFactorForR);
    // At r=8 the bound is 152 and never binds; memory binds first (see ValidateScryptMemoryCap).

    // The four fixtures that carry the legacy shape must keep loading.
    for (const char* fixture : {"key.json", "key_bitcoin.json", "empty-accounts.json", "legacy-private-key.json"}) {
        SCOPED_TRACE(fixture);
        EXPECT_NO_THROW(StoredKey::load(testDataPath(fixture)));
    }
    EXPECT_EQ(toString(ScryptValidationError::invalidCostFactorForR),
              "Cost factor n is too large for block size r (log2(n) must be less than 19 * r)");
}

TEST(StoredKey, ValidateScryptMemoryCap) {
    // scrypt allocates V = 128*r*N, B = 128*r*p and XY = 256*r + 64; the cap is on the total.
    // Standard preset (N=262144, r=8, p=1) is 256 MiB and must pass; livepeer.json is exactly that.
    EXPECT_FALSE(validationErrorOf(1u << 18, 8, 1).has_value());
    EXPECT_NO_THROW(StoredKey::load(testDataPath("livepeer.json")));

    // N axis: previously admitted by the overflow check alone, at 2 GiB.
    expectValidationError(1u << 21, 8, 1, ScryptValidationError::scryptMemoryTooLarge);
    // 2^19 at r=8 is exactly 512 MiB in V; with B and XY it is just over the cap.
    expectValidationError(1u << 19, 8, 1, ScryptValidationError::scryptMemoryTooLarge);
    // p axis: passes every other check with a 256-byte V while B alone is 4 GiB. This is the
    // regression test for capping V alone, which would have let it through.
    expectValidationError(2, 1, 33554431, ScryptValidationError::scryptMemoryTooLarge);

    EXPECT_EQ(toString(ScryptValidationError::scryptMemoryTooLarge),
              "Parameters would require too much scrypt memory (V + B + XY exceeds the limit)");
}

TEST(StoredKey, ValidateScryptWorkCap) {
    // CPU time is proportional to n * r * p; the memory cap does not bound it because p multiplies
    // the work while adding only 128*r bytes each. Cap: 16x the Standard preset (2^21 -> 2^25).
    EXPECT_EQ(ScryptParameters::maxScryptWork, 1ULL << 25);
    EXPECT_FALSE(validationErrorOf(1u << 18, 8, 1).has_value()); // Standard, 2^21
    EXPECT_FALSE(validationErrorOf(1u << 18, 1, 8).has_value()); // legacy geth shape, also 2^21

    // Boundary on the p axis (the N axis at r=8 hits the memory cap first): exactly 2^25 passes,
    // one more p is rejected. Both are ~256 MiB, so memory is not what decides here.
    EXPECT_FALSE(validationErrorOf(1u << 18, 8, 16).has_value());
    expectValidationError(1u << 18, 8, 17, ScryptValidationError::scryptWorkTooLarge);

    // The case from review: passes 19r, passes the memory cap at ~508 MiB, ~500,000x Standard.
    expectValidationError(1u << 18, 1, 3900000, ScryptValidationError::scryptWorkTooLarge);
    // And the p-heavy shape just under the memory cap: ~1,000,000x Standard.
    expectValidationError(1u << 20, 2, 1048573, ScryptValidationError::scryptWorkTooLarge);

    EXPECT_EQ(toString(ScryptValidationError::scryptWorkTooLarge),
              "Parameters would require too much CPU time (n * r * p exceeds the limit)");
}

TEST(StoredKey, ParseRejectsExcessiveScryptParams) {
    // The same bounds, reached through the JSON import path.
    const auto baseJson = StoredKey::load(testDataPath("scrypt-empty-salt.json")).json();
    struct Params { uint32_t n, r, p; const char* why; };
    for (const auto& c : {Params{1u << 19, 1, 8, "log2(n) >= 19r"},
                          Params{1u << 21, 8, 1, "2 GiB via N"},
                          Params{2, 1, 33554431, "4 GiB via p"},
                          Params{1u << 18, 1, 3900000, "~500,000x Standard CPU, under the memory cap"}}) {
        SCOPED_TRACE(c.why);
        auto j = baseJson;
        j["crypto"]["kdfparams"]["n"] = c.n;
        j["crypto"]["kdfparams"]["r"] = c.r;
        j["crypto"]["kdfparams"]["p"] = c.p;
        EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
    }
    EXPECT_NO_THROW(StoredKey::createWithJson(baseJson));
}

TEST(StoredKey, EncryptRejectsNonDefaultDkLen) {
    // `ScryptParameters::desiredKeyLength` is a public field, so it can hold a value that never
    // passed `validate()`. The encrypting constructor used to size `derivedKey` from it and then
    // hand the buffer to the AES key schedule and `computeMAC`, both of which read fixed offsets of
    // up to 32 bytes. Anything but 32 must be refused before the allocation. On the unfixed code
    // this loop is a heap-buffer-overflow under ASAN (and a null read for dkLen == 0).
    const auto plaintext = TW::data(string("secret"));
    const vector<TWStoredKeyEncryption> ciphers = {
        TWStoredKeyEncryptionAes128Ctr, TWStoredKeyEncryptionAes192Ctr, TWStoredKeyEncryptionAes256Ctr};
    // Includes lengths that would NOT overflow for a given cipher (16 for aes-128, 24 for aes-192)
    // and lengths above 32, to pin the rule as "exactly 32", not merely "at least keylen".
    const vector<size_t> badLengths = {0, 1, 15, 16, 24, 31, 33, 64};

    for (const auto cipher : ciphers) {
        const auto cipherParams = AESParameters::AESParametersFromEncryption(cipher);
        for (const auto dkLen : badLengths) {
            SCOPED_TRACE("cipher=" + to_string(static_cast<int>(cipher)) + " dkLen=" + to_string(dkLen));
            auto scryptParams = ScryptParameters::minimal();
            scryptParams.desiredKeyLength = dkLen; // bypasses validate()
            EXPECT_THROW({ EncryptedPayload p(gPassword, plaintext, cipherParams, scryptParams); },
                         std::invalid_argument);
        }

        // The default length is still accepted and round-trips.
        const auto payload = EncryptedPayload(gPassword, plaintext, cipherParams, ScryptParameters::minimal());
        EXPECT_EQ(payload.decrypt(gPassword).get(), plaintext);
    }
}

TEST(StoredKey, FixEncryptionRejectsNonDefaultDkLen) {
    // End-to-end regression for the reported path: a keystore with a short salt whose scrypt params
    // carry `dklen: 1`, passed to `fixEncryption`. The field is set on the loaded key rather than in
    // the JSON, since parse-time validation rejects such a file outright; this way the test still
    // exercises shouldFix() -> regenerateWithRecommendedParams() -> the guarded constructor.
    // `decrypt()` never reads `dklen`, so the MAC stays valid and the payload decryptable;
    // `shouldFix()` triggers on the short salt and re-encryption reaches the guarded constructor.
    // On the unfixed code this is the out-of-bounds read; now it must throw, and the two-phase
    // `fixEncryption` must leave the original payload untouched.
    auto key = StoredKey::load(testDataPath("scrypt-empty-salt.json"));
    std::get<ScryptParameters>(key.payload.params.kdfParams).desiredKeyLength = 1;
    ASSERT_TRUE(key.payload.params.shouldFix());
    ASSERT_NO_THROW(key.payload.decrypt(gPassword)); // MAC still valid: decrypt ignores dklen
    const auto jsonBefore = key.json();

    EXPECT_THROW(key.fixEncryption(gPassword), std::invalid_argument);
    EXPECT_EQ(key.json(), jsonBefore);
}

TEST(StoredKey, EncryptRejectsInvalidScryptParams) {
    // The constructor re-runs `validate()` on the (public, hence mutable) scrypt fields, so a bad
    // `n`, `r` or `p` is reported as an invalid argument and never reaches scrypt(), where the same
    // failure would be indistinguishable from an allocation failure.
    const auto plaintext = TW::data(string("secret"));
    const auto cipherParams = AESParameters::AESParametersFromEncryption(TWStoredKeyEncryptionAes128Ctr);

    const auto expectInvalid = [&](const char* what, const ScryptParameters& params) {
        SCOPED_TRACE(what);
        EXPECT_THROW({ EncryptedPayload p(gPassword, plaintext, cipherParams, params); }, std::invalid_argument);
    };

    auto params = ScryptParameters::minimal();
    params.n = 3;
    expectInvalid("n not a power of two", params);

    params = ScryptParameters::minimal();
    params.n = 1;
    expectInvalid("n below 2", params);

    params = ScryptParameters::minimal();
    params.p = 0;
    expectInvalid("p == 0", params);

    params = ScryptParameters::minimal();
    params.r = 0;
    expectInvalid("r == 0", params);

    params = ScryptParameters::minimal();
    params.r = 1u << 15;
    params.p = 1u << 15;
    expectInvalid("r * p >= 2^30", params);

    // Unmodified presets still pass.
    EXPECT_NO_THROW({ EncryptedPayload p(gPassword, plaintext, cipherParams, ScryptParameters::minimal()); });
}

TEST(StoredKey, DecryptReportsDerivationFailure) {
    // `decrypt()` checks scrypt()'s return value. Force a failure through the public field with a
    // cost factor scrypt rejects (EINVAL) on an otherwise valid key. Before the check, the all-zero
    // derived key failed the MAC comparison and the failure was reported as a wrong password.
    auto key = StoredKey::load(testDataPath("scrypt-empty-salt.json"));
    ASSERT_NO_THROW(key.payload.decrypt(gPassword));
    std::get<ScryptParameters>(key.payload.params.kdfParams).n = 3;
    try {
        key.payload.decrypt(gPassword);
        FAIL() << "Missing expected DecryptionError::derivationFailed";
    } catch (const DecryptionError& error) {
        EXPECT_EQ(error, DecryptionError::derivationFailed);
    }
}

TEST(StoredKey, ScryptParametersCtorRejectsZeroRAndP) {
    // `validate()` divides by `p` and by `r` in its overflow check. Zero for either was an integer
    // division by zero (SIGFPE on x86-64); now it is a validation error raised before that division.
    // The JSON path is covered by ParseRejectsZeroRAndP; this pins the value constructor.
    const auto salt = Data(32, 0x01);
    for (const auto [r, p] : {std::pair<uint32_t, uint32_t>{0, 1}, std::pair<uint32_t, uint32_t>{8, 0}, std::pair<uint32_t, uint32_t>{0, 0}}) {
        SCOPED_TRACE("r=" + to_string(r) + " p=" + to_string(p));
        try {
            ScryptParameters params(salt, ScryptParameters::minimalN, r, p, ScryptParameters::defaultDesiredKeyLength);
            FAIL() << "Missing expected std::invalid_argument";
        } catch (const std::invalid_argument& e) {
            EXPECT_NE(string(e.what()).find("must be greater than 0"), string::npos) << e.what();
        }
    }
}

TEST(StoredKey, ParseRejectsNonDefaultDkLen) {
    // wallet-core derives exactly 32 bytes on both the encrypt and decrypt paths, so `dklen` is a
    // format field: anything but 32 is rejected at parse. This closes, at the trust boundary, the
    // heap OOB read from a short dklen undersizing the derived-key buffer, and the oversized
    // allocation from a huge one. The fixture is otherwise valid, so dklen is the only reason to
    // reject. 137438953440 == ((1ULL << 32) - 1) * 32 was the old (inclusive) upper bound.
    const auto baseJson = StoredKey::load(testDataPath("scrypt-empty-salt.json")).json();
    ASSERT_EQ(baseJson["crypto"]["kdfparams"]["dklen"], 32);

    for (const auto dkLen : {0ull, 1ull, 16ull, 24ull, 31ull, 33ull, 64ull, 137438953440ull}) {
        SCOPED_TRACE(dkLen);
        auto j = baseJson;
        j["crypto"]["kdfparams"]["dklen"] = dkLen;
        EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
    }
}

TEST(StoredKey, ParseDkLenNumericForms) {
    const auto baseJson = StoredKey::load(testDataPath("scrypt-empty-salt.json")).json();

    // Only the integer 32 is accepted, in either nlohmann storage type: `number_unsigned`, which the
    // parser produces for a non-negative integer in a file, and `number_integer`, which an in-memory
    // assignment from a signed literal produces.
    {
        auto j = baseJson;
        j["crypto"]["kdfparams"]["dklen"] = 32u;
        ASSERT_TRUE(j["crypto"]["kdfparams"]["dklen"].is_number_unsigned());
        EXPECT_NO_THROW(StoredKey::createWithJson(j));
    }
    {
        auto j = baseJson;
        j["crypto"]["kdfparams"]["dklen"] = 32;
        ASSERT_FALSE(j["crypto"]["kdfparams"]["dklen"].is_number_unsigned());
        ASSERT_TRUE(j["crypto"]["kdfparams"]["dklen"].is_number_integer());
        EXPECT_NO_THROW(StoredKey::createWithJson(j));
    }

    // Everything else is rejected with std::invalid_argument. `32.0` is a JSON float that nlohmann
    // silently converted before this change, so it loaded; rejecting it is deliberate — dklen is an
    // integer field, and accepting floats would mean casting from double. `"32"` was rejected before
    // too, but via nlohmann::type_error; asserting invalid_argument makes this a real check of the
    // new guard rather than a no-op.
    ASSERT_TRUE(nlohmann::json(32.0).is_number_float());
    const vector<nlohmann::json> rejected = {32.0, 32.7, 1e300, -4, "32", true, nullptr};
    for (const auto& value : rejected) {
        SCOPED_TRACE(value.dump());
        auto j = baseJson;
        j["crypto"]["kdfparams"]["dklen"] = value;
        EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
    }
}

TEST(StoredKey, ScryptParametersCtorRejectsNonDefaultDkLen) {
    // The five-argument constructor runs validate() too; the presets pass 32 and must still work.
    // It throws std::invalid_argument with the same message as the JSON path, not the bare
    // ScryptValidationError enum, so a `catch (const std::exception&)` sees it.
    const auto salt = Data(32, 0x01);
    EXPECT_NO_THROW({ ScryptParameters p(salt, ScryptParameters::minimalN, ScryptParameters::defaultR, ScryptParameters::minimalP, 32); });
    for (const std::size_t dkLen : {std::size_t(1), std::size_t(16), std::size_t(64)}) {
        SCOPED_TRACE(dkLen);
        try {
            ScryptParameters p(salt, ScryptParameters::minimalN, ScryptParameters::defaultR, ScryptParameters::minimalP, dkLen);
            FAIL() << "Missing expected std::invalid_argument";
        } catch (const std::exception& e) {
            EXPECT_EQ(string(e.what()), "Invalid scrypt parameters: Desired key length must be 32");
        }
    }
}


TEST(StoredKey, ParseNprNumericForms) {
    // n, p and r must be JSON unsigned integers fitting in uint32_t. Before this change they were
    // converted implicitly: a float was truncated, a negative wrapped, and a value above UINT32_MAX
    // was narrowed. The fixture holds n=16384, p=4, r=8; the float form of each valid value is the
    // key case, since it loaded before and is rejected now by decision.
    const auto baseJson = StoredKey::load(testDataPath("scrypt-empty-salt.json")).json();
    const auto& kdf = baseJson["crypto"]["kdfparams"];
    ASSERT_EQ(kdf["n"], 16384); ASSERT_EQ(kdf["p"], 4); ASSERT_EQ(kdf["r"], 8);

    struct Case { const char* field; nlohmann::json validFloat; };
    for (const auto& c : {Case{"n", 16384.0}, Case{"p", 4.0}, Case{"r", 8.0}}) {
        ASSERT_TRUE(c.validFloat.is_number_float());
        const vector<nlohmann::json> rejected = {c.validFloat, 0.5, -1, "16384", 4294967296ull, true, nullptr};
        for (const auto& value : rejected) {
            SCOPED_TRACE(string(c.field) + " = " + value.dump());
            auto j = baseJson;
            j["crypto"]["kdfparams"][c.field] = value;
            EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
        }
        // The valid value assigned from a signed literal is stored as number_integer, not
        // number_unsigned, and must load like the parsed form.
        {
            SCOPED_TRACE(string(c.field) + " as signed-literal storage");
            auto j = baseJson;
            j["crypto"]["kdfparams"][c.field] = static_cast<int>(c.validFloat.get<double>());
            ASSERT_FALSE(j["crypto"]["kdfparams"][c.field].is_number_unsigned());
            EXPECT_NO_THROW(StoredKey::createWithJson(j));
        }
    }
    // Unchanged fixture still loads, so the rejections above are due to the type/range checks alone.
    EXPECT_NO_THROW(StoredKey::createWithJson(baseJson));
}

TEST(StoredKey, ParseRejectsZeroRAndP) {
    // validate() divides by p and by r in its overflow check. With either at zero that is undefined
    // behaviour: SIGFPE on x86-64, and on AArch64 a silent 0 that happened to reject via the overflow
    // branch. Both must now be rejected explicitly, before the division. The message is checked so
    // this test distinguishes the new zero check from the accidental overflow rejection on ARM.
    const auto baseJson = StoredKey::load(testDataPath("scrypt-empty-salt.json")).json();
    for (const char* field : {"p", "r"}) {
        SCOPED_TRACE(field);
        auto j = baseJson;
        // An in-memory `0` literal is stored as number_integer; the parser accepts that storage
        // type too, so the value reaches validate() and the zero check is the one firing.
        j["crypto"]["kdfparams"][field] = 0;
        try {
            StoredKey::createWithJson(j);
            FAIL() << "expected std::invalid_argument";
        } catch (const std::invalid_argument& e) {
            EXPECT_NE(string(e.what()).find("must be greater than 0"), string::npos) << e.what();
        }
    }
}

TEST(StoredKey, ParsePbkdf2IterationsRange) {
    // `c` used to be assigned straight into uint32_t after a type check only, so 4294967296 wrapped
    // to zero iterations. It now goes through the shared range-checked parser, like scrypt's n/p/r.
    const auto baseJson = StoredKey::load(testDataPath("pbkdf2-empty-salt.json")).json();
    ASSERT_EQ(baseJson["crypto"]["kdf"], "pbkdf2");
    ASSERT_EQ(baseJson["crypto"]["kdfparams"]["c"], 262144);

    const vector<nlohmann::json> rejected = {4294967296ull, 262144.0, -1, "262144", true, nullptr};
    for (const auto& value : rejected) {
        SCOPED_TRACE(value.dump());
        auto j = baseJson;
        j["crypto"]["kdfparams"]["c"] = value;
        EXPECT_THROW(StoredKey::createWithJson(j), std::invalid_argument);
    }
    // Both integer storage types load, and UINT32_MAX is the inclusive upper bound.
    for (const nlohmann::json value : {nlohmann::json(262144), nlohmann::json(262144u), nlohmann::json(4294967295ull)}) {
        SCOPED_TRACE(value.dump());
        auto j = baseJson;
        j["crypto"]["kdfparams"]["c"] = value;
        EXPECT_NO_THROW(StoredKey::createWithJson(j));
    }
}

// Keystore generated by wallet-core 4.10.1, which silently skipped non-hardened steps on Ed25519 curves
// instead of failing, so the private keys below are the keys those accounts really used.
// It holds one account with a legacy path for every Ed25519-family coin: Hedera, IOST and Everscale
// use their old registry default paths, Stellar has a non-hardened step in the middle, and all other
// coins have a trailing one. A hardened Solana path, Cardano and Ethereum must stay unchanged.
TEST(StoredKey, LoadFixesLegacyDerivationPaths) {
    struct Expected {
        TWCoinType coin;
        const char* legacyPath;
        const char* fixedPath;
        const char* privateKey;
    };
    const std::vector<Expected> expected = {
        {TWCoinTypeHedera, "m/44'/3030'/0'/0'/0", "m/44'/3030'/0'/0'", "e84aad33a8b37882ad967cbbfd8f014c1507c30552d39a8d3cae549065d827c9"},
        {TWCoinTypeAptos, "m/44'/637'/0'/0'/0'/0", "m/44'/637'/0'/0'/0'", "c4d0775dd7a8c69e5eb13fadb28919a4d0cf82d9d4d5555c412f35356466fc83"},
        {TWCoinTypeSui, "m/44'/784'/0'/0'/0'/0", "m/44'/784'/0'/0'/0'", "87a8e65e2e92dcd9a28a65a536674c1e8ad2b8ef36fbd11d4d7c541855fe9063"},
        {TWCoinTypeStellar, "m/44'/148'/0/0'", "m/44'/148'/0'", "7bf6edc0fa37db7ef8f8084e17d6dbbbd0b5f6762f8193e4ae117f23c4c9ecf1"},
        {TWCoinTypeNano, "m/44'/165'/0'/0", "m/44'/165'/0'", "7a4e54a10a92017757648d249df251fa524fead13be652403d1d527afafa1b3c"},
        {TWCoinTypeNimiq, "m/44'/242'/0'/0'/0", "m/44'/242'/0'/0'", "d173daaf5ca5bdb4e72b812e481e1d8dd74aee684909b37d679860d75714daff"},
        {TWCoinTypeAlgorand, "m/44'/283'/0'/0'/0'/0", "m/44'/283'/0'/0'/0'", "ca8828626ceffe0398f80c42426d254bda4296307824b698aaad1faaedb18a9b"},
        {TWCoinTypePolkadot, "m/44'/354'/0'/0'/0'/0", "m/44'/354'/0'/0'/0'", "00fd04878925bc0f1c89af0b4240593af0c5360f092a96949926a713165f1493"},
        {TWCoinTypeEverscale, "m/44'/396'/0'/0/0", "m/44'/396'/0'", "50332f1dedc043744ddf2caaeb08fd6d9c135b76b62dfc294987561e08c88f8b"},
        {TWCoinTypeNEAR, "m/44'/397'/0'/0", "m/44'/397'/0'", "8c3854c86407a6ee5e48e9c6ead96a6377784fb3b6f868f3e6dd615660926cd4"},
        {TWCoinTypeAion, "m/44'/425'/0'/0'/0'/0", "m/44'/425'/0'/0'/0'", "8b3b8585c33aae69b08a2db42e85135b9fd6724dd0f8e20f5a46c2af35a5958f"},
        {TWCoinTypeKusama, "m/44'/434'/0'/0'/0'/0", "m/44'/434'/0'/0'/0'", "9cf7e98a433d57703248d203cc4b610ca103897bd1a467e8d970196df74bc0e5"},
        {TWCoinTypeAcala, "m/44'/787'/0'/0'/0'/0", "m/44'/787'/0'/0'/0'", "7206b99b5261f8523dccba0eb562d343840631cf32e81207ce252b5609dd9f50"},
        {TWCoinTypeAeternity, "m/44'/457'/0'/0'/0'/0", "m/44'/457'/0'/0'/0'", "c1b642ca7c08c74d7e5fe0241c717e5379598dcd15a78b9cf72059dd676c7471"},
        {TWCoinTypeSolana, "m/44'/501'/0'/0", "m/44'/501'/0'", "d81b5c525979e487736b69cb84ed8331559de17294f38491b304555c26687e83"},
        {TWCoinTypeMultiversX, "m/44'/508'/0'/0'/0'/0", "m/44'/508'/0'/0'/0'", "7bed60b5c6f744a2be4db96d82e41a8126c8388cd889832adfc0ae966f2fe981"},
        {TWCoinTypeOasis, "m/44'/474'/0'/0", "m/44'/474'/0'", "a7974d59d83b454860eced08e70d4a41d58aa45f7cc17b307adb53167f9450d7"},
        {TWCoinTypeTezos, "m/44'/1729'/0'/0'/0", "m/44'/1729'/0'/0'", "ef40168a31a10f9c4489f4b11aefd5f39647378bdd7c31373be5abcb65acb2c9"},
        {TWCoinTypeKin, "m/44'/2017'/0'/0", "m/44'/2017'/0'", "82c636a1c8515f2152008500767fa9343164336c76d0ccef8e0dc68887a922a0"},
        {TWCoinTypeWaves, "m/44'/5741564'/0'/0'/0'/0", "m/44'/5741564'/0'/0'/0'", "42e8a07d98a255d5d42383a4e8876322268a2db9b2b72a9ddd14619208770770"},
        {TWCoinTypeIOST, "m/44'/899'/0'/0/0", "m/44'/899'/0'", "1e66d6c1999dc94cee1497b5ec7b6672f60cce3317bd1f85285292b7c68c5fa6"},
        {TWCoinTypeTON, "m/44'/607'/0'/0", "m/44'/607'/0'", "5ec90db063e782a3dd030a96c7377222ecdfef39c9890cfa78762b3a1de8492c"},
        {TWCoinTypePactus, "m/44'/21888'/3'/0'/0", "m/44'/21888'/3'/0'", "8a46b1d4b4bb0ed427d9eabcee893163d49ee88a16ffbab5843b1ccf5c7a42e8"},
        {TWCoinTypePolymesh, "m/44'/595'/0'/0'/0'/0", "m/44'/595'/0'/0'/0'", "d781e9c88a617535711848ebfcc8394d32da2e10fc1bf0128d40349e0cca65e8"},
        {TWCoinTypeSolana, "m/44'/501'/0'/0'", "m/44'/501'/0'/0'", "d49a5fa7f77593534c7afd2ba8dc8e9d8b007bc6ec65fe8df25ffe6fafc57151"},
        {TWCoinTypeCardano, "m/1852'/1815'/0'/0/0", "m/1852'/1815'/0'/0/0", "089e59fe8eab91ac53551d7a0330d7751c0548362c9b97dde2e1165cef6d6c4dce82e4118d2482e991b0eada5865d0678e34705ccbc19c57034db3ce8ecb3f7fa5fbf512b9b10fbe8619b08c5cbc7bacd25ae20d7372a47f2c95582d08d759a77066a7c527576b2a317affe79333e1d5fc9c8d2f1afb733acd368fcef26d6c4d958d4af348be4f2d455d4377577ca1787790db3342ea346e2e0c8e14cfa65d9654e47328b3ac427062fddd4f1f914d67eb4f72b1f1ede60391671806b046bfbd"},
        {TWCoinTypeEthereum, "m/44'/60'/0'/0/0", "m/44'/60'/0'/0/0", "7c31f39a3be635a842da243e5c5e4da6885b04d302288b812449c07604f7f8f7"},
    };

    const auto key = StoredKey::load(testDataPath("BackwardCompatibility/4.10.1.json"));
    const auto wallet = key.wallet(gPassword);

    // Loading fixes the paths, and saving keeps them fixed: same private keys and addresses as generated by 4.10.1.
    const auto reloaded = StoredKey::createWithJson(key.json());
    for (const auto* loaded : {&key, &reloaded}) {
        ASSERT_EQ(loaded->accounts.size(), expected.size());
        for (size_t i = 0; i < expected.size(); ++i) {
            SCOPED_TRACE(expected[i].legacyPath);
            const auto& account = loaded->accounts[i];
            ASSERT_EQ(account.coin, expected[i].coin);
            EXPECT_EQ(account.derivationPath.string(), expected[i].fixedPath);
            const auto privateKey = wallet.getKey(account.coin, account.derivationPath);
            EXPECT_EQ(hex(privateKey.bytes), expected[i].privateKey);
            EXPECT_EQ(hex(privateKey.getPublicKey(TW::publicKeyType(account.coin)).bytes), account.publicKey);
            EXPECT_EQ(TW::deriveAddress(account.coin, privateKey), account.address);
            // The legacy path itself cannot be derived anymore.
            if (std::string(expected[i].legacyPath) != expected[i].fixedPath) {
                EXPECT_THROW(wallet.getKey(account.coin, DerivationPath(expected[i].legacyPath)), std::invalid_argument);
            }
        }
    }
    auto mutableKey = key;
    EXPECT_EQ(hex(mutableKey.privateKey(TWCoinTypeHedera, gPassword).bytes), expected[0].privateKey);
}

// Accounts that share a key keep their own entries: e.g. several Hedera account IDs controlled by one key.
TEST(StoredKey, LoadKeepsAccountsWithSameFixedPath) {
    auto key = StoredKey::createWithMnemonic("name", gPassword, gMnemonic, TWStoredKeyEncryptionLevelDefault);
    key.addAccount("0.0.1001", TWCoinTypeHedera, TWDerivationDefault, DerivationPath("m/44'/3030'/0'/0'/0"), "", "");
    key.addAccount("0.0.1002", TWCoinTypeHedera, TWDerivationDefault, DerivationPath("m/44'/3030'/0'/0'/1"), "", "");

    const auto loaded = StoredKey::createWithJson(key.json());

    ASSERT_EQ(loaded.accounts.size(), 2ul);
    EXPECT_EQ(loaded.accounts[0].address, "0.0.1001");
    EXPECT_EQ(loaded.accounts[1].address, "0.0.1002");
    EXPECT_EQ(loaded.accounts[0].derivationPath.string(), "m/44'/3030'/0'/0'");
    EXPECT_EQ(loaded.accounts[1].derivationPath.string(), "m/44'/3030'/0'/0'");
}

} // namespace TW::Keystore
