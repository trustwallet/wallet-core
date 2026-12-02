// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <TrustWalletCore/TWEthereumMessageSigner.h>

#include "Ethereum/Address.h"
#include "Ethereum/MessageSigner.h"
#include "HexCoding.h"
#include "Keystore/StoredKeySigning.h"
#include "memory/memzero_wrapper.h"
#include "rust/Wrapper.h"

namespace TW::internal {

TWString* _Nonnull TWEthereumMessageSignerSignCommon(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull message, Ethereum::MessageType msgType, Ethereum::MessageSigner::MaybeChainId chainId = std::nullopt) {
    try {
        const auto signature = TW::Ethereum::MessageSigner::signMessage(privateKey->impl, TWStringUTF8Bytes(message), msgType, chainId);
        return TWStringCreateWithUTF8Bytes(signature.c_str());
    } catch (...) {
        return TWStringCreateWithUTF8Bytes("");
    }
}

TWString* _Nonnull TWEthereumMessageSignerSignTypedCommon(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull message, Ethereum::MessageType msgType, Ethereum::MessageSigner::MaybeChainId chainId = std::nullopt) {
    try {
        const auto signature = TW::Ethereum::MessageSigner::signTypedData(privateKey->impl, TWStringUTF8Bytes(message), msgType, chainId);
        return TWStringCreateWithUTF8Bytes(signature.c_str());
    } catch (...) {
        return TWStringCreateWithUTF8Bytes("");
    }
}

} // namespace TW::internal

TWString* _Nonnull TWEthereumMessageSignerSignTypedMessage(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull messageJson) {
    return TW::internal::TWEthereumMessageSignerSignTypedCommon(privateKey, messageJson, TW::Ethereum::MessageType::Legacy);
}

TWString* _Nonnull TWEthereumMessageSignerSignTypedMessageEip155(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull messageJson, int chainId) {
    return TW::internal::TWEthereumMessageSignerSignTypedCommon(privateKey, messageJson, TW::Ethereum::MessageType::Eip155, static_cast<std::size_t>(chainId));
}

TWString* _Nonnull TWEthereumMessageSignerSignMessage(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull message) {
    return TW::internal::TWEthereumMessageSignerSignCommon(privateKey, message, TW::Ethereum::MessageType::Legacy);
}

TWString* _Nonnull TWEthereumMessageSignerSignMessageImmutableX(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull message) {
    return TW::internal::TWEthereumMessageSignerSignCommon(privateKey, message, TW::Ethereum::MessageType::ImmutableX);
}

TWString* _Nonnull TWEthereumMessageSignerSignMessageEip155(const struct TWPrivateKey* _Nonnull privateKey, TWString* _Nonnull message, int chainId) {
    return TW::internal::TWEthereumMessageSignerSignCommon(privateKey, message, TW::Ethereum::MessageType::Eip155, static_cast<std::size_t>(chainId));
}

bool TWEthereumMessageSignerVerifyMessage(const struct TWPublicKey* _Nonnull publicKey, TWString* _Nonnull message, TWString* _Nonnull signature) {
    return TW::Ethereum::MessageSigner::verifyMessage(publicKey->impl, TWStringUTF8Bytes(message), TWStringUTF8Bytes(signature));
}

namespace {

using TW::Keystore::StoredKeyResult;

bool isEvm(TWCoinType coin) {
    return TWCoinTypeBlockchain(coin) == TWBlockchainEthereum;
}

TWStoredKeyResultData* _Nonnull failure(TWStoredKeyError error, const char* message) {
    return TW::Keystore::newResult(StoredKeyResult::failure(error, message));
}

// A hex signature as the message signers return it ("" when they fail) as a 65-byte r || s || v.
StoredKeyResult signatureResult(const std::string& signature) {
    auto bytes = TW::parse_hex(signature);
    if (bytes.size() != 65) {
        return StoredKeyResult::failure(TWStoredKeyErrorSigningFailed, "signer returned no signature");
    }
    return StoredKeyResult::success(std::move(bytes));
}

// The key hex-encoded, as the Rust Biz and EIP-7702 signers take it; wiped when it goes out of scope.
TW::ZeroizingString keyHex(const TW::PrivateKey& privateKey) {
    return TW::ZeroizingString(TW::hex(privateKey.bytes));
}

} // namespace

struct TWStoredKeyResultData* _Nonnull TWEthereumMessageSignerSignMessageWithStoredKey(const struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull message) {
    if (!isEvm(coin)) {
        return failure(TWStoredKeyErrorUnsupportedCoin, "coin is not an EVM coin");
    }
    // The message signer takes a string and signs the bytes of a hex-encoded one, so any bytes work.
    const auto hexMessage = TW::hexEncoded(*static_cast<const TW::Data*>(message));
    return TW::Keystore::withStoredKey(key, coin, TWStringUTF8Bytes(address), *static_cast<const TW::Data*>(password), [&hexMessage](const TW::PrivateKey& privateKey) {
        return signatureResult(TW::Ethereum::MessageSigner::signMessage(privateKey, hexMessage, TW::Ethereum::MessageType::Legacy));
    });
}

struct TWStoredKeyResultData* _Nonnull TWEthereumMessageSignerSignTypedMessageWithStoredKey(const struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWString* _Nonnull messageJson) {
    if (!isEvm(coin)) {
        return failure(TWStoredKeyErrorUnsupportedCoin, "coin is not an EVM coin");
    }
    const std::string json = TWStringUTF8Bytes(messageJson);
    if (TW::Ethereum::MessageSigner::typedDataPreImageHash(json).size() != 32) {
        return failure(TWStoredKeyErrorInvalidInput, "typed data does not parse");
    }
    return TW::Keystore::withStoredKey(key, coin, TWStringUTF8Bytes(address), *static_cast<const TW::Data*>(password), [&json](const TW::PrivateKey& privateKey) {
        return signatureResult(TW::Ethereum::MessageSigner::signTypedData(privateKey, json, TW::Ethereum::MessageType::Legacy));
    });
}

struct TWStoredKeyResultData* _Nonnull TWEthereumMessageSignerSignBizUserOpHashWithStoredKey(const struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull chainId, TWString* _Nonnull codeAddress, TWString* _Nonnull codeName, TWString* _Nonnull codeVersion, TWString* _Nonnull typeHash, TWString* _Nonnull domainSeparatorHash, TWString* _Nonnull userOpHash) { // NOSONAR(cpp:S107): C ABI mirrors TWBizGetEncodedHash
    if (!isEvm(coin)) {
        return failure(TWStoredKeyErrorUnsupportedCoin, "coin is not an EVM coin");
    }
    // The signed hash always names the signing account itself as `sender`.
    const TW::Rust::TWDataWrapper chainIdRust = *static_cast<const TW::Data*>(chainId);
    const TW::Rust::TWStringWrapper codeAddressRust = TWStringUTF8Bytes(codeAddress);
    const TW::Rust::TWStringWrapper codeNameRust = TWStringUTF8Bytes(codeName);
    const TW::Rust::TWStringWrapper codeVersionRust = TWStringUTF8Bytes(codeVersion);
    const TW::Rust::TWStringWrapper typeHashRust = TWStringUTF8Bytes(typeHash);
    const TW::Rust::TWStringWrapper domainSeparatorHashRust = TWStringUTF8Bytes(domainSeparatorHash);
    const TW::Rust::TWStringWrapper senderRust = TWStringUTF8Bytes(address);
    const TW::Rust::TWStringWrapper userOpHashRust = TWStringUTF8Bytes(userOpHash);
    const TW::Rust::TWDataWrapper encoded = TW::Rust::tw_biz_get_encoded_hash(chainIdRust.get(), codeAddressRust.get(), codeNameRust.get(), codeVersionRust.get(),
                                                                              typeHashRust.get(), domainSeparatorHashRust.get(), senderRust.get(), userOpHashRust.get());
    if (!encoded.ptr) {
        return failure(TWStoredKeyErrorInvalidInput, "Biz hash could not be computed from the input");
    }
    const TW::Rust::TWStringWrapper hashRust = TW::hexEncoded(encoded.toDataOrDefault());
    return TW::Keystore::withStoredKey(key, coin, TWStringUTF8Bytes(address), *static_cast<const TW::Data*>(password), [&hashRust](const TW::PrivateKey& privateKey) {
        const auto keyString = keyHex(privateKey);
        const TW::Rust::TWStringWrapper keyRust = keyString.get();
        const TW::Rust::TWDataWrapper signature = TW::Rust::tw_biz_get_signed_hash(hashRust.get(), keyRust.get());
        if (!signature.ptr) {
            return StoredKeyResult::failure(TWStoredKeyErrorSigningFailed, "signer returned no signature");
        }
        return StoredKeyResult::success(signature.toDataOrDefault());
    });
}

struct TWStoredKeyResultData* _Nonnull TWEthereumMessageSignerSignEip7702AuthorizationWithStoredKey(const struct TWStoredKey* _Nonnull key, enum TWCoinType coin, TWString* _Nonnull address, TWData* _Nonnull password, TWData* _Nonnull chainId, TWString* _Nonnull contractAddress, TWData* _Nonnull nonce) {
    if (!isEvm(coin)) {
        return failure(TWStoredKeyErrorUnsupportedCoin, "coin is not an EVM coin");
    }
    const std::string contract = TWStringUTF8Bytes(contractAddress);
    const TW::Rust::TWDataWrapper chainIdRust = *static_cast<const TW::Data*>(chainId);
    const TW::Rust::TWStringWrapper contractRust = contract;
    const TW::Rust::TWDataWrapper nonceRust = *static_cast<const TW::Data*>(nonce);
    if (!TW::Ethereum::Address::isValid(contract) ||
        !TW::Rust::TWDataWrapper(TW::Rust::tw_eip7702_get_authorization_hash(chainIdRust.get(), contractRust.get(), nonceRust.get())).ptr) {
        return failure(TWStoredKeyErrorInvalidInput, "authorization hash could not be computed from the input");
    }
    return TW::Keystore::withStoredKey(key, coin, TWStringUTF8Bytes(address), *static_cast<const TW::Data*>(password), [&chainIdRust, &contractRust, &nonceRust](const TW::PrivateKey& privateKey) {
        const auto keyString = keyHex(privateKey);
        const TW::Rust::TWStringWrapper keyRust = keyString.get();
        const TW::Rust::TWStringWrapper json = TW::Rust::tw_eip7702_sign_authorization(chainIdRust.get(), contractRust.get(), nonceRust.get(), keyRust.get());
        if (!json) {
            return StoredKeyResult::failure(TWStoredKeyErrorSigningFailed, "signer returned no authorization");
        }
        return StoredKeyResult::success(TW::data(json.toStringOrDefault()));
    });
}
