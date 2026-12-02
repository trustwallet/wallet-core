// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include "StoredKeySigning.h"

#include "Coin.h"
#include "Keystore/EncryptionParameters.h"
#include "memory/memzero_wrapper.h"

#include <memory>
#include <optional>
#include <string_view>

namespace TW::Keystore {

using Result = StoredKeyResult;

// Decrypts a private-key stored key into `key`. The decrypted bytes are wiped whether or not they
// form a valid key.
static void loadPrivateKey(const StoredKey& storedKey, TWCoinType coin, const Data& password, std::optional<PrivateKey>& key) {
    const ZeroizingData secret(storedKey.payload.decrypt(password));
    key.emplace(secret.get(), TWCoinTypeCurve(coin));
}

// Decrypts the stored key with `password` into the key of `account`. Maps decryption failures to their
// errors: MAC mismatch → wrong password; unsupported KDF / cipher → unsupported key format; anything
// else wrong with the payload (corrupt cipher data, a decrypted mnemonic or private key that is not
// valid) → decryption failed.
static Result decryptKey(const StoredKey& storedKey, TWCoinType coin, const Account& account, const Data& password, std::optional<PrivateKey>& key) {
    try {
        if (storedKey.type == StoredKeyType::privateKey) {
            loadPrivateKey(storedKey, coin, password, key);
        } else {
            const auto wallet = storedKey.wallet(password);
            key.emplace(wallet.getKey(coin, account.derivationPath));
        }
    } catch (const DecryptionError& error) {
        using enum DecryptionError;
        switch (error) {
        case invalidPassword:
            return Result::failure(TWStoredKeyErrorWrongPassword, "wrong password");
        case unsupportedKDF:
        case unsupportedCipher:
            return Result::failure(TWStoredKeyErrorUnsupportedKeyFormat, "unsupported keystore KDF or cipher");
        default:
            return Result::failure(TWStoredKeyErrorDecryptionFailed, "keystore payload is invalid");
        }
    } catch (const std::invalid_argument&) {
        // The MAC check passed (or the payload never got that far) but the plaintext is not a valid
        // mnemonic or private key. Anything else (e.g. a scrypt resource failure) is `internal`.
        return Result::failure(TWStoredKeyErrorDecryptionFailed, "keystore payload is invalid");
    }
    return Result::success({});
}

// The single account of (`coin`, `address`), or the error why there is none.
static Result findAccount(const StoredKey& storedKey, TWCoinType coin, std::string_view address, std::optional<Account>& account) {
    for (const auto& candidate : storedKey.getAccounts(coin)) {
        if (candidate.address != address) {
            continue;
        }
        if (account.has_value() && account->derivationPath != candidate.derivationPath) {
            return Result::failure(TWStoredKeyErrorAccountMismatch, "address is stored under several derivation paths");
        }
        account = candidate;
    }
    if (!account.has_value()) {
        return Result::failure(TWStoredKeyErrorAccountNotFound, "no account for coin and address");
    }
    return Result::success({});
}

template <typename Operation>
static Result runWithKey(const StoredKey& storedKey, TWCoinType coin, const std::string& address, const Data& password, const Operation& operation) {
    std::optional<Account> account;
    if (auto found = findAccount(storedKey, coin, address, account); !found.ok()) {
        return found;
    }
    // `PrivateKey` and `HDWallet` wipe their own buffers when they go out of scope.
    std::optional<PrivateKey> key;
    if (auto decrypted = decryptKey(storedKey, coin, *account, password, key); !decrypted.ok()) {
        return decrypted;
    }
    if (TW::deriveAddress(coin, *key, account->derivation) != address) {
        return Result::failure(TWStoredKeyErrorAccountMismatch, "derived address does not match the account");
    }
    return operation(*key);
}

Result withStoredKey(const StoredKey& storedKey, TWCoinType coin, const std::string& address, const Data& password, const KeyOperation& operation) {
    try {
        return runWithKey(storedKey, coin, address, password, operation);
    } catch (...) { // NOSONAR(cpp:S2738): any exception nothing mapped to its own error is `internal`
        return Result::failure(TWStoredKeyErrorInternal, "unexpected exception");
    }
}

struct TWStoredKeyResultData* _Nonnull newResult(StoredKeyResult result) {
    return std::make_unique<::TWStoredKeyResultData>(std::move(result)).release();
}

struct TWStoredKeyResultData* _Nonnull withStoredKey(const struct TWStoredKey* _Nonnull key, TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, const KeyOperation& operation) {
    try {
        const std::string addressString = TWStringUTF8Bytes(address);
        const ZeroizingData passwordData(data(TWDataBytes(password), TWDataSize(password)));
        return newResult(withStoredKey(key->impl, coin, addressString, passwordData.get(), operation));
    } catch (...) { // NOSONAR(cpp:S2738): e.g. out of memory while copying the arguments
        return newResult(Result::failure(TWStoredKeyErrorInternal, "unexpected exception"));
    }
}

} // namespace TW::Keystore
