// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <TrustWalletCore/TWEthereumMessageSigner.h>

#include "Coin.h"
#include "Ethereum/Address.h"
#include "Ethereum/MessageSigner.h"
#include "HexCoding.h"
#include "memory/memzero_wrapper.h"
#include "rust/Wrapper.h"

#include <algorithm>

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

// The key hex-encoded, as the Rust Biz and EIP-7702 signers take it; wiped when it goes out of scope.
// `TW::hex` wipes its Rust buffer, and its result is moved, not copied, into the wrapper.
static TW::ZeroizingString keyHex(const struct TWPrivateKey* _Nonnull privateKey) {
    return TW::ZeroizingString(TW::hex(privateKey->impl.bytes));
}

TWData* _Nullable TWEthereumMessageSignerSignBizUserOpHash(const struct TWPrivateKey* _Nonnull privateKey, TWData* _Nonnull chainId, TWString* _Nonnull codeAddress, TWString* _Nonnull codeName, TWString* _Nonnull codeVersion, TWString* _Nonnull typeHash, TWString* _Nonnull domainSeparatorHash, TWString* _Nonnull userOpHash) { // NOSONAR(cpp:S107): C ABI mirrors TWBizGetEncodedHash
    try {
        // The signed hash always names the signing account itself as `sender`.
        const TW::Rust::TWDataWrapper chainIdRust = *static_cast<const TW::Data*>(chainId);
        const TW::Rust::TWStringWrapper codeAddressRust = TWStringUTF8Bytes(codeAddress);
        const TW::Rust::TWStringWrapper codeNameRust = TWStringUTF8Bytes(codeName);
        const TW::Rust::TWStringWrapper codeVersionRust = TWStringUTF8Bytes(codeVersion);
        const TW::Rust::TWStringWrapper typeHashRust = TWStringUTF8Bytes(typeHash);
        const TW::Rust::TWStringWrapper domainSeparatorHashRust = TWStringUTF8Bytes(domainSeparatorHash);
        const TW::Rust::TWStringWrapper senderRust = TW::deriveAddress(TWCoinTypeEthereum, privateKey->impl);
        const TW::Rust::TWStringWrapper userOpHashRust = TWStringUTF8Bytes(userOpHash);
        const TW::Rust::TWDataWrapper encoded = TW::Rust::tw_biz_get_encoded_hash(chainIdRust.get(), codeAddressRust.get(), codeNameRust.get(), codeVersionRust.get(),
                                                                                  typeHashRust.get(), domainSeparatorHashRust.get(), senderRust.get(), userOpHashRust.get());
        if (!encoded.ptr) {
            return nullptr;
        }
        const TW::Rust::TWStringWrapper hashRust = TW::hexEncoded(encoded.toDataOrDefault());
        const auto key = keyHex(privateKey);
        const TW::Rust::TWStringWrapper keyRust = key.get();
        const TW::Rust::TWDataWrapper signature = TW::Rust::tw_biz_get_signed_hash(hashRust.get(), keyRust.get());
        if (!signature.ptr) {
            return nullptr;
        }
        const auto bytes = signature.toDataOrDefault();
        return TWDataCreateWithBytes(bytes.data(), bytes.size());
    } catch (...) {
        return nullptr;
    }
}

TWString* _Nullable TWEthereumMessageSignerSignEip7702Authorization(const struct TWPrivateKey* _Nonnull privateKey, TWData* _Nonnull chainId, TWString* _Nonnull contractAddress, TWData* _Nonnull nonce) {
    try {
        const std::string contract = TWStringUTF8Bytes(contractAddress);
        if (!TW::Ethereum::Address::isValid(contract)) {
            return nullptr;
        }
        // Under EIP-7702, chain id 0 makes the authorization valid on every chain, so anyone could
        // replay the delegation elsewhere. Refuse it, and empty data, which also reads as 0.
        const auto& chainIdBytes = *static_cast<const TW::Data*>(chainId);
        if (std::all_of(chainIdBytes.begin(), chainIdBytes.end(), [](auto byte) { return byte == 0; })) {
            return nullptr;
        }
        const TW::Rust::TWDataWrapper chainIdRust = chainIdBytes;
        const TW::Rust::TWStringWrapper contractRust = contract;
        const TW::Rust::TWDataWrapper nonceRust = *static_cast<const TW::Data*>(nonce);
        const auto key = keyHex(privateKey);
        const TW::Rust::TWStringWrapper keyRust = key.get();
        const TW::Rust::TWStringWrapper json = TW::Rust::tw_eip7702_sign_authorization(chainIdRust.get(), contractRust.get(), nonceRust.get(), keyRust.get());
        if (!json) {
            return nullptr;
        }
        return TWStringCreateWithUTF8Bytes(json.toStringOrDefault().c_str());
    } catch (...) {
        return nullptr;
    }
}

bool TWEthereumMessageSignerVerifyMessage(const struct TWPublicKey* _Nonnull publicKey, TWString* _Nonnull message, TWString* _Nonnull signature) {
    return TW::Ethereum::MessageSigner::verifyMessage(publicKey->impl, TWStringUTF8Bytes(message), TWStringUTF8Bytes(signature));
}
