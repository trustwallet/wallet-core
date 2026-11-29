// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include "Entry.h"

#include "Address.h"
#include "CashAddress.h"
#include "ExchangeAddress.h"
#include "SegwitAddress.h"
#include "Signer.h"
#include "SigHashType.h"

namespace TW::Bitcoin {

const EntryV2 bitcoinV2Dispatcher;

bool Entry::validateAddress(TWCoinType coin, const std::string& address, const PrefixVariant& addressPrefix) const {
    auto* base58Prefix = std::get_if<Base58Prefix>(&addressPrefix);
    auto* hrp = std::get_if<Bech32Prefix>(&addressPrefix);
    bool isValidBase58 = base58Prefix ? Address::isValid(address, {{base58Prefix->p2pkh}, {base58Prefix->p2sh}}) : false;
    bool isValidHrp = hrp ? SegwitAddress::isValid(address, *hrp) : false;

    switch (coin) {
    case TWCoinTypeBitcoin:
    case TWCoinTypeDigiByte:
    case TWCoinTypeLitecoin:
    case TWCoinTypeMonacoin:
    case TWCoinTypeQtum:
    case TWCoinTypeViacoin:
    case TWCoinTypeBitcoinBlake2b:
    case TWCoinTypeBitcoinGold:
    case TWCoinTypeSyscoin:
    case TWCoinTypeStratis:
        return isValidBase58 || isValidHrp;
    case TWCoinTypeBitcoinCash:
        return base58Prefix ? isValidBase58 : BitcoinCashAddress::isValid(address);
    case TWCoinTypeECash:
        return base58Prefix ? isValidBase58 : ECashAddress::isValid(address);
    case TWCoinTypeFiro:
        return isValidBase58 || ExchangeAddress::isValid(address);
    case TWCoinTypeDash:
    case TWCoinTypeDogecoin:
    case TWCoinTypePivx:
    case TWCoinTypeRavencoin:
    default:
        return isValidBase58;
    }
}

std::string Entry::normalizeAddress(TWCoinType coin, const std::string& address) const {
    switch (coin) {
    case TWCoinTypeBitcoinCash:
        // normalized with bitcoincash: prefix
        if (BitcoinCashAddress::isValid(address)) {
            return BitcoinCashAddress(address).string();
        }
        return address;

    case TWCoinTypeECash:
        // normalized with ecash: prefix
        if (ECashAddress::isValid(address)) {
            return ECashAddress(address).string();
        }
        return address;

    default:
        // no change
        return address;
    }
}

std::string Entry::deriveAddress(TWCoinType coin, const PublicKey& publicKey, TWDerivation derivation, const PrefixVariant& addressPrefix) const {
    byte p2pkh = getFromPrefixPkhOrDefault(addressPrefix, coin);
    const char* hrp = getFromPrefixHrpOrDefault(addressPrefix, coin);

    switch (coin) {
    case TWCoinTypeBitcoin:
    case TWCoinTypeLitecoin:
    case TWCoinTypeDigiByte:
    case TWCoinTypeViacoin:
    case TWCoinTypeBitcoinBlake2b:
    case TWCoinTypeBitcoinGold:
    case TWCoinTypeSyscoin:
    case TWCoinTypeStratis:
        switch (derivation) {
        case TWDerivationBitcoinLegacy:
        case TWDerivationLitecoinLegacy:
            return Address(publicKey, p2pkh).string();

        case TWDerivationBitcoinTestnet:
            return SegwitAddress::createTestnetFromPublicKey(publicKey).string();

        case TWDerivationBitcoinTaproot:
            return bitcoinV2Dispatcher.deriveAddress(coin, publicKey, derivation, addressPrefix);

        case TWDerivationBitcoinSegwit:
        case TWDerivationDefault:
        default:
            return SegwitAddress(publicKey, hrp).string();
        }

    case TWCoinTypeBitcoinCash:
        return BitcoinCashAddress(publicKey).string();

    case TWCoinTypeECash:
        return ECashAddress(publicKey).string();

    case TWCoinTypeFiro:
        if (std::get_if<ExchangePrefix>(&addressPrefix)) {
            return ExchangeAddress(publicKey).string();
        }
        return Address(publicKey, p2pkh).string();

    case TWCoinTypeDash:
    case TWCoinTypeDogecoin:
    case TWCoinTypeMonacoin:
    case TWCoinTypePivx:
    case TWCoinTypeQtum:
    case TWCoinTypeRavencoin:
    default:
        return Address(publicKey, p2pkh).string();
    }
}

template <typename CashAddress>
inline Data cashAddressToData(const CashAddress&& addr) {
    return subData(addr.getData(), 1);
}

Data Entry::addressToData(TWCoinType coin, const std::string& address) const {
    switch (coin) {
    case TWCoinTypeBitcoinCash:
        return cashAddressToData(BitcoinCashAddress(address));

    case TWCoinTypeECash:
        return cashAddressToData(ECashAddress(address));

    case TWCoinTypeFiro: {
        // check if it is a legacy address
        if (Address::isValid(address)) {
            const auto addr = Address(address);
            return {addr.bytes.begin() + 1, addr.bytes.end()};
        } else if (ExchangeAddress::isValid(address)) {
            const auto addr = ExchangeAddress(address);
            return {addr.bytes.begin() + 3, addr.bytes.end()};
        }
        return {};
    }

    default: {
        const auto decoded = SegwitAddress::decode(address);
        if (!std::get<2>(decoded)) {
            // check if it is a legacy address
            if (Address::isValid(address)) {
                const auto addr = Address(address);
                return {addr.bytes.begin() + 1, addr.bytes.end()};
            }
            return {Data()};
        }
        return std::get<0>(decoded).witnessProgram;
    }
    }
}

// Bind the network to the public API selection, including when coin_type is omitted.
template <typename Output, typename Operation>
static Data xbtRequest(TWCoinType coin, const Data& bytes, Operation operation) {
    Proto::SigningInput input;
    Output output;
    if (!input.ParseFromArray(bytes.data(), static_cast<int>(bytes.size()))) {
        output.set_error(Common::Proto::Error_input_parse);
    } else {
        const auto hashType = hashTypeForCoin(coin);
        if ((input.coin_type() != 0 && input.coin_type() != coin) || input.has_signing_v2() ||
            (input.hash_type() != 0 && input.hash_type() != hashType)) {
            output.set_error(Common::Proto::Error_invalid_params);
        } else {
            input.set_coin_type(coin);
            input.set_hash_type(hashType);
            try {
                output = operation(input);
            } catch (const std::exception&) {
                output.set_error(Common::Proto::Error_invalid_params);
            }
        }
    }
    return data(output.SerializeAsString());
}

void Entry::sign(TWCoinType coin, const Data& dataIn, Data& dataOut) const {
    if (coin == TWCoinTypeBitcoinBlake2b) {
        dataOut = xbtRequest<Proto::SigningOutput>(coin, dataIn, [](const auto& input) { return Signer::sign(input); });
        return;
    }
    signTemplate<Signer, Proto::SigningInput, Proto::SigningOutput>(dataIn, dataOut);
}

void Entry::plan(TWCoinType coin, const Data& dataIn, Data& dataOut) const {
    if (coin == TWCoinTypeBitcoinBlake2b) {
        dataOut = xbtRequest<Proto::TransactionPlan>(coin, dataIn, Signer::plan);
        return;
    }
    planTemplate<Signer, Proto::SigningInput, Proto::TransactionPlan>(dataIn, dataOut);
}

Data Entry::preImageHashes(TWCoinType coin, const Data& txInputData) const {
    if (coin == TWCoinTypeBitcoinBlake2b) {
        return xbtRequest<Proto::PreSigningOutput>(coin, txInputData, Signer::preImageHashes);
    }
    return txCompilerTemplate<Proto::SigningInput, Proto::PreSigningOutput>(
        txInputData, [](auto&& input, auto&& output) { output = Signer::preImageHashes(input); });
}

void Entry::compile(TWCoinType coin, const Data& txInputData, const std::vector<Data>& signatures,
                    const std::vector<PublicKey>& publicKeys, Data& dataOut) const {
    if (coin == TWCoinTypeBitcoinBlake2b) {
        dataOut = xbtRequest<Proto::SigningOutput>(coin, txInputData, [&](const auto& input) {
            return Signer::compile(input, signatures, publicKeys);
        });
        return;
    }
    auto txCompilerFunctor = [&signatures, &publicKeys](auto&& input, auto&& output) noexcept {
        output = Signer::compile(input, signatures, publicKeys);
    };
    dataOut = txCompilerTemplate<Proto::SigningInput, Proto::SigningOutput>(txInputData,
                                                                            txCompilerFunctor);
}

} // namespace TW::Bitcoin
