// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <TrustWalletCore/TWStoredKey.h>

#include "../Coin.h"
#include "Data.h"
#include "../HDWallet.h"
#include "../Keystore/StoredKey.h"
#include "../Keystore/SealedSigner.h"
#include "../HexCoding.h"
#include <memory>
#include <stdexcept>
#include <cassert>

namespace KeyStore = TW::Keystore;

struct TWStoredKey* _Nullable TWStoredKeyLoad(TWString* _Nonnull path) {
    try {
        const auto& pathString = *reinterpret_cast<const std::string*>(path);
        return new TWStoredKey{ KeyStore::StoredKey::load(pathString) };
    } catch (...) {
        return nullptr;
    }
}

struct TWStoredKey* _Nonnull TWStoredKeyCreateLevelAndEncryption(TWString* _Nonnull name, TWData* _Nonnull password, enum TWStoredKeyEncryptionLevel encryptionLevel, enum TWStoredKeyEncryption encryption) {
    const auto& nameString = *reinterpret_cast<const std::string*>(name);
    const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
    return new TWStoredKey{ KeyStore::StoredKey::createWithMnemonicRandom(nameString, passwordData, encryptionLevel, encryption) };
}

struct TWStoredKey* _Nonnull TWStoredKeyCreateLevel(TWString* _Nonnull name, TWData* _Nonnull password, enum TWStoredKeyEncryptionLevel encryptionLevel) {
   return TWStoredKeyCreateLevelAndEncryption(name, password, encryptionLevel, TWStoredKeyEncryptionAes128Ctr);
}

struct TWStoredKey* _Nonnull TWStoredKeyCreateEncryption(TWString* _Nonnull name, TWData* _Nonnull password, enum TWStoredKeyEncryption encryption) {
    return TWStoredKeyCreateLevelAndEncryption(name, password, TWStoredKeyEncryptionLevelDefault, encryption);
}

struct TWStoredKey* _Nonnull TWStoredKeyCreate(TWString* _Nonnull name, TWData* _Nonnull password) {
    return TWStoredKeyCreateLevelAndEncryption(name, password, TWStoredKeyEncryptionLevelDefault, TWStoredKeyEncryptionAes128Ctr);
}

struct TWStoredKey* _Nullable TWStoredKeyImportPrivateKey(TWData* _Nonnull privateKey, TWString* _Nonnull name, TWData* _Nonnull password, enum TWCoinType coin) {
    return TWStoredKeyImportPrivateKeyWithEncryption(privateKey, name, password, coin, TWStoredKeyEncryptionAes128Ctr);
}

struct TWStoredKey* _Nullable TWStoredKeyImportPrivateKeyWithEncryption(TWData* _Nonnull privateKey, TWString* _Nonnull name, TWData* _Nonnull password, enum TWCoinType coin, enum TWStoredKeyEncryption encryption) {
    try {
        const auto& privateKeyData = *reinterpret_cast<const TW::Data*>(privateKey);
        const auto& nameString = *reinterpret_cast<const std::string*>(name);
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        return new TWStoredKey{ KeyStore::StoredKey::createWithPrivateKeyAddDefaultAddress(nameString, passwordData, coin, privateKeyData, encryption) };
    } catch (...) {
        return nullptr;
    }
}

struct TWStoredKey* _Nullable TWStoredKeyImportPrivateKeyWithEncryptionAndDerivation(
    TWData* _Nonnull privateKey,
    TWString* _Nonnull name,
    TWData* _Nonnull password,
    enum TWCoinType coin,
    enum TWStoredKeyEncryption encryption,
    enum TWDerivation derivation
) {
    try {
        const auto& privateKeyData = *reinterpret_cast<const TW::Data*>(privateKey);
        const auto& nameString = *reinterpret_cast<const std::string*>(name);
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        return new TWStoredKey{ KeyStore::StoredKey::createWithPrivateKeyAddDefaultAddress(nameString, passwordData, coin, privateKeyData, encryption, derivation) };
    } catch (...) {
        return nullptr;
    }
}

struct TWStoredKey* _Nullable TWStoredKeyImportPrivateKeyEncoded(TWString* _Nonnull privateKey, TWString* _Nonnull name, TWData* _Nonnull password, enum TWCoinType coin) {
    return TWStoredKeyImportPrivateKeyEncodedWithEncryption(privateKey, name, password, coin, TWStoredKeyEncryptionAes128Ctr);
}

struct TWStoredKey* _Nullable TWStoredKeyImportPrivateKeyEncodedWithEncryption(TWString* _Nonnull privateKey, TWString* _Nonnull name, TWData* _Nonnull password, enum TWCoinType coin, enum TWStoredKeyEncryption encryption) {
    try {
        const auto& privateKeyString = *reinterpret_cast<const std::string*>(privateKey);
        const auto& nameString = *reinterpret_cast<const std::string*>(name);
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        return new TWStoredKey{ KeyStore::StoredKey::createWithEncodedPrivateKeyAddDefaultAddress(nameString, passwordData, coin, privateKeyString, encryption) };
    } catch (...) {
        return nullptr;
    }
}

struct TWStoredKey* _Nullable TWStoredKeyImportPrivateKeyEncodedWithEncryptionAndDerivation(
    TWString* _Nonnull privateKey,
    TWString* _Nonnull name,
    TWData* _Nonnull password,
    enum TWCoinType coin,
    enum TWStoredKeyEncryption encryption,
    enum TWDerivation derivation
) {
    try {
        const auto& privateKeyString = *reinterpret_cast<const std::string*>(privateKey);
        const auto& nameString = *reinterpret_cast<const std::string*>(name);
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        return new TWStoredKey{ KeyStore::StoredKey::createWithEncodedPrivateKeyAddDefaultAddress(nameString, passwordData, coin, privateKeyString, encryption, derivation) };
    } catch (...) {
        return nullptr;
    }
}

struct TWStoredKey* _Nullable TWStoredKeyImportHDWallet(TWString* _Nonnull mnemonic, TWString* _Nonnull name, TWData* _Nonnull password, enum TWCoinType coin) {
    return TWStoredKeyImportHDWalletWithEncryption(mnemonic, name, password, coin, TWStoredKeyEncryptionAes128Ctr);
}


struct TWStoredKey* _Nullable TWStoredKeyImportHDWalletWithEncryption(TWString* _Nonnull mnemonic, TWString* _Nonnull name, TWData* _Nonnull password, enum TWCoinType coin, enum TWStoredKeyEncryption encryption) {
    try {
        const auto& mnemonicString = *reinterpret_cast<const std::string*>(mnemonic);
        const auto& nameString = *reinterpret_cast<const std::string*>(name);
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        return new TWStoredKey{ KeyStore::StoredKey::createWithMnemonicAddDefaultAddress(nameString, passwordData, mnemonicString, coin, encryption) };
    } catch (...) {
        return nullptr;
    }
}

struct TWStoredKey* _Nullable TWStoredKeyImportJSON(TWData* _Nonnull json) {
    try {
        const auto& d = *reinterpret_cast<const TW::Data*>(json);
        const auto parsed = nlohmann::json::parse(std::string(d.begin(), d.end()));
        return new TWStoredKey{ KeyStore::StoredKey::createWithJson(parsed) };
    } catch (...) {
        return nullptr;
    }
}

void TWStoredKeyDelete(struct TWStoredKey* _Nonnull key) {
    delete key;
}

TWString* _Nullable TWStoredKeyIdentifier(struct TWStoredKey* _Nonnull key) {
    if (!key->impl.id) {
        return nullptr;
    }
    return TWStringCreateWithUTF8Bytes(key->impl.id->c_str());
}

TWString* _Nonnull TWStoredKeyName(struct TWStoredKey* _Nonnull key) {
    return TWStringCreateWithUTF8Bytes(key->impl.name.c_str());
}

bool TWStoredKeyIsMnemonic(struct TWStoredKey* _Nonnull key) {
    return key->impl.type == KeyStore::StoredKeyType::mnemonicPhrase;
}

size_t TWStoredKeyAccountCount(struct TWStoredKey* _Nonnull key) {
    return key->impl.accounts.size();
}

struct TWAccount* _Nullable TWStoredKeyAccount(struct TWStoredKey* _Nonnull key, size_t index) {
    if (index >= key->impl.accounts.size()) {
        return nullptr;
    }

    return new TWAccount{ key->impl.accounts[index] };
}

struct TWAccount* _Nullable TWStoredKeyAccountForCoin(struct TWStoredKey* _Nonnull key, enum TWCoinType coin, struct TWHDWallet* _Nullable wallet) {
    try {
        const auto account = key->impl.account(coin, (wallet ? &wallet->impl : nullptr));
        // Note: std::optional.value() is not available in XCode with target < iOS 12, using *
        return (!account.has_value()) ? nullptr : new TWAccount{ *account };
    } catch (...) {
        return nullptr;
    }
}

struct TWAccount* _Nullable TWStoredKeyAccountForCoinDerivation(struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWDerivation derivation, struct TWHDWallet* _Nullable wallet) {
    try {
        if (wallet == nullptr) {
            return nullptr;
        }
        const auto account = key->impl.account(coin, derivation, wallet->impl);
        return new TWAccount{ account };
    } catch (...) {
        return nullptr;
    }
}

void TWStoredKeyRemoveAccountForCoin(struct TWStoredKey* _Nonnull key, enum TWCoinType coin) {
    key->impl.removeAccount(coin);
}

void TWStoredKeyRemoveAccountForCoinDerivation(struct TWStoredKey* _Nonnull key, enum TWCoinType coin, enum TWDerivation derivation) {
    key->impl.removeAccount(coin, derivation);
}

void TWStoredKeyRemoveAccountForCoinDerivationPath(struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull derivationPath) {
    try {
        const auto dp = TW::DerivationPath(*reinterpret_cast<const std::string*>(derivationPath));
        key->impl.removeAccount(coin, dp);
    } catch (...) {
    }
}

void TWStoredKeyAddAccountDerivation(struct TWStoredKey* _Nonnull key, TWString* _Nonnull address, enum TWCoinType coin, enum TWDerivation derivation, TWString* _Nonnull derivationPath, TWString* _Nonnull publicKey, TWString* _Nonnull extendedPublicKey) {
    try {
        const auto& addressString = *reinterpret_cast<const std::string*>(address);
        const auto& publicKeyString = *reinterpret_cast<const std::string*>(publicKey);
        const auto& extendedPublicKeyString = *reinterpret_cast<const std::string*>(extendedPublicKey);
        const auto dp = TW::DerivationPath(*reinterpret_cast<const std::string*>(derivationPath));
        key->impl.addAccount(addressString, coin, derivation, dp, publicKeyString, extendedPublicKeyString);
    } catch (...) {
    }
}

void TWStoredKeyAddAccount(struct TWStoredKey* _Nonnull key, TWString* _Nonnull address, enum TWCoinType coin, TWString* _Nonnull derivationPath, TWString* _Nonnull publicKey, TWString* _Nonnull extendedPublicKey) {
    return TWStoredKeyAddAccountDerivation(key, address, coin, TWDerivationDefault, derivationPath, publicKey, extendedPublicKey);
}

bool TWStoredKeyStore(struct TWStoredKey* _Nonnull key, TWString* _Nonnull path) {
    try {
        const auto& pathString = *reinterpret_cast<const std::string*>(path);
        key->impl.store(pathString);
        return true;
    } catch (...) {
        return false;
    }
}

bool TWStoredKeyStoreWithTemporaryFile(struct TWStoredKey* _Nonnull key, TWString* _Nonnull path, TWString* _Nonnull temporaryPath) {
    try {
        const auto& pathString = *reinterpret_cast<const std::string*>(path);
        const auto& temporaryPathString = *reinterpret_cast<const std::string*>(temporaryPath);
        key->impl.storeWithTemporaryFile(pathString, temporaryPathString);
        return true;
    } catch (...) {
        return false;
    }
}

TWData* _Nullable TWStoredKeyDecryptPrivateKey(struct TWStoredKey* _Nonnull key, TWData* _Nonnull password) {
    try {
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        const auto data = key->impl.payload.decrypt(passwordData);
        return TWDataCreateWithBytes(data.data(), data.size());
    } catch (...) {
        return nullptr;
    }
}

TWString* _Nullable TWStoredKeyDecryptPrivateKeyEncoded(struct TWStoredKey* _Nonnull key, TWData* _Nonnull password) {
    try {
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        const auto encodedStr = key->impl.decryptPrivateKeyEncoded(passwordData);
        return TWStringCreateWithUTF8Bytes(encodedStr.c_str());
    } catch (...) {
        return nullptr;
    }
}

bool TWStoredKeyHasPrivateKeyEncoded(struct TWStoredKey* _Nonnull key) {
    return key->impl.encodedPayload.has_value();
}

TWString* _Nullable TWStoredKeyDecryptMnemonic(struct TWStoredKey* _Nonnull key, TWData* _Nonnull password) {
    try {
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        const auto data = key->impl.payload.decrypt(passwordData);
        const auto string = std::string(data.begin(), data.end());
        return TWStringCreateWithUTF8Bytes(string.c_str());
    } catch (...) {
        return nullptr;
    }
}

struct TWPrivateKey* _Nullable TWStoredKeyPrivateKey(struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWData* _Nonnull password) {
    try {
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        return new TWPrivateKey{ key->impl.privateKey(coin, passwordData) };
    } catch (...) {
        return nullptr;
    }
}

// Sealed signing: every call returns a result object, never null. The sealed functions map every
// failure to an error code themselves; the catch here only covers failures outside them (e.g. out of
// memory while copying the arguments).
// Ownership of the result passes to the caller, who frees it with TWStoredKeySignResultDelete.
template <typename Body>
static struct TWStoredKeySignResult* _Nonnull sealedResult(const Body& body) {
    try {
        return std::make_unique<TWStoredKeySignResult>(body()).release();
    } catch (...) {
        return std::make_unique<TWStoredKeySignResult>(
            TW::Keystore::SealedSignResult::failure(TWStoredKeySignErrorInternal, "unexpected exception")).release();
    }
}

struct TWStoredKeySignResult* _Nonnull TWStoredKeySign(struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull input) {
    return sealedResult([key, coin, address, password, input] {
        const auto& addressString = *static_cast<const std::string*>(address);
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        const auto& inputData = *static_cast<const TW::Data*>(input);
        return TW::Keystore::sealedSign(key->impl, coin, addressString, passwordData, inputData);
    });
}

struct TWStoredKeySignResult* _Nonnull TWStoredKeySignEthereumMessage(struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull message) {
    return sealedResult([key, coin, address, password, message] {
        const auto& addressString = *static_cast<const std::string*>(address);
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        const auto& messageData = *static_cast<const TW::Data*>(message);
        return TW::Keystore::sealedSignEthereumPersonalMessage(key->impl, coin, addressString, passwordData, messageData);
    });
}

struct TWStoredKeySignResult* _Nonnull TWStoredKeySignEthereumTypedData(struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWString* _Nonnull typedData) {
    return sealedResult([key, coin, address, password, typedData] {
        const auto& addressString = *static_cast<const std::string*>(address);
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        const auto& typedDataString = *static_cast<const std::string*>(typedData);
        return TW::Keystore::sealedSignEthereumTypedData(key->impl, coin, addressString, passwordData, typedDataString);
    });
}

struct TWStoredKeySignResult* _Nonnull TWStoredKeySignTronMessage(struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull message) {
    return sealedResult([key, coin, address, password, message] {
        const auto& addressString = *static_cast<const std::string*>(address);
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        const auto& messageData = *static_cast<const TW::Data*>(message);
        return TW::Keystore::sealedSignTronMessage(key->impl, coin, addressString, passwordData, messageData);
    });
}

struct TWStoredKeySignResult* _Nonnull TWStoredKeySignSolanaMessage(struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull message) {
    return sealedResult([key, coin, address, password, message] {
        const auto& addressString = *static_cast<const std::string*>(address);
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        const auto& messageData = *static_cast<const TW::Data*>(message);
        return TW::Keystore::sealedSignSolanaMessage(key->impl, coin, addressString, passwordData, messageData);
    });
}

// One parameter per `TWBizGetEncodedHash` field (minus `sender`, fixed to `address`), as the TW C ABI
// takes no structs; the C++ side bundles them into a `BizUserOpHashInput`.
struct TWStoredKeySignResult* _Nonnull TWStoredKeySignBizUserOpHash(struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull chainId, TWString* _Nonnull codeAddress, TWString* _Nonnull codeName, TWString* _Nonnull codeVersion, TWString* _Nonnull typeHash, TWString* _Nonnull domainSeparatorHash, TWString* _Nonnull userOpHash) { // NOSONAR(cpp:S107): C ABI mirrors TWBizGetEncodedHash
    return sealedResult([key, coin, address, password, chainId, codeAddress, codeName, codeVersion, typeHash, domainSeparatorHash, userOpHash] {
        const auto& addressString = *static_cast<const std::string*>(address);
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        const TW::Keystore::BizUserOpHashInput input{
            *static_cast<const TW::Data*>(chainId),
            *static_cast<const std::string*>(codeAddress),
            *static_cast<const std::string*>(codeName),
            *static_cast<const std::string*>(codeVersion),
            *static_cast<const std::string*>(typeHash),
            *static_cast<const std::string*>(domainSeparatorHash),
            *static_cast<const std::string*>(userOpHash),
        };
        return TW::Keystore::sealedSignBizUserOpHash(key->impl, coin, addressString, passwordData, input);
    });
}

struct TWStoredKeySignResult* _Nonnull TWStoredKeySignEip7702Authorization(struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull chainId, TWString* _Nonnull contractAddress, TWData* _Nonnull nonce) {
    return sealedResult([key, coin, address, password, chainId, contractAddress, nonce] {
        const auto& addressString = *static_cast<const std::string*>(address);
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        return TW::Keystore::sealedSignEip7702Authorization(
            key->impl, coin, addressString, passwordData, *static_cast<const TW::Data*>(chainId),
            *static_cast<const std::string*>(contractAddress), *static_cast<const TW::Data*>(nonce));
    });
}

struct TWHDWallet* _Nullable TWStoredKeyWallet(struct TWStoredKey* _Nonnull key, TWData* _Nonnull password) {
    try {
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        return new TWHDWallet{ key->impl.wallet(passwordData) };
    } catch (...) {
        return nullptr;
    }
}

TWData* _Nullable TWStoredKeyExportJSON(struct TWStoredKey* _Nonnull key) {
    try {
        const auto json = key->impl.json().dump();
        return TWDataCreateWithBytes(reinterpret_cast<const uint8_t*>(json.data()), json.size());
    } catch (...) {
        return nullptr;
    }
}

bool TWStoredKeyFixAddresses(struct TWStoredKey* _Nonnull key, TWData* _Nonnull password) {
    try {
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        key->impl.fixAddresses(passwordData);
        return true;
    } catch (...) {
        return false;
    }
}

bool TWStoredKeyFixEncryption(struct TWStoredKey* _Nonnull key, TWData* _Nonnull password) {
    try {
        const auto passwordData = TW::data(TWDataBytes(password), TWDataSize(password));
        key->impl.fixEncryption(passwordData);
        return true;
    } catch (...) {
        return false;
    }
}

bool TWStoredKeyUpdateAddress(struct TWStoredKey* _Nonnull key, enum TWCoinType coin) {
    try {
        return key->impl.updateAddress(coin);
    } catch (...) {
        return false;
    }
}

TWString* _Nullable TWStoredKeyEncryptionParameters(struct TWStoredKey* _Nonnull key) {
    if (!key->impl.id) {
        return nullptr;
    }
    const std::string params = key->impl.payload.json().dump();
    return TWStringCreateWithUTF8Bytes(params.c_str());
}
