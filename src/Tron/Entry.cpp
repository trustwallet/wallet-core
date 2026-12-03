// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include "Entry.h"
#include "Address.h"
#include "Serialization.h"
#include "Signer.h"
#include "memory/memzero_wrapper.h"
#include "../proto/TransactionCompiler.pb.h"

using namespace std;

namespace TW::Tron {
// Note: avoid business logic from here, rather just call into classes like Address, Signer, etc.

bool Entry::validateAddress([[maybe_unused]] TWCoinType coin, const std::string& address, [[maybe_unused]] const PrefixVariant& addressPrefix) const {
    return Address::isValid(address);
}

std::string Entry::deriveAddress([[maybe_unused]] TWCoinType coin, const PublicKey& publicKey, [[maybe_unused]] TWDerivation derivation, [[maybe_unused]] const PrefixVariant& addressPrefix) const {
    return Address(publicKey).string();
}

void Entry::sign([[maybe_unused]] TWCoinType coin, const TW::Data& dataIn, TW::Data& dataOut) const {
    signTemplate<Signer, Proto::SigningInput, Proto::SigningOutput>(dataIn, dataOut);
}

void Entry::signWithPrivateKey([[maybe_unused]] TWCoinType coin, const Data& dataIn, const PrivateKey& privateKey, Data& dataOut) const {
    Proto::SigningInput input;
    if (!input.ParseFromArray(dataIn.data(), static_cast<int>(dataIn.size())) || !input.private_key().empty()) {
        return;
    }
    input.set_private_key(privateKey.bytes.data(), privateKey.bytes.size());
    auto& key = *input.mutable_private_key();
    Proto::SigningOutput output;
    try {
        output = Signer::sign(input);
    } catch (...) { // NOSONAR(cpp:S2738): any failure must still wipe the injected key
        // Wipe the injected key on every path, then report no output.
        memzero(key.data(), key.size());
        return;
    }
    memzero(key.data(), key.size());
    dataOut = data(output.SerializeAsString());
}

Data Entry::preImageHashes([[maybe_unused]] TWCoinType coin, const Data& txInputData) const {

    return txCompilerTemplate<Proto::SigningInput, TxCompiler::Proto::PreSigningOutput>(
        txInputData, [](const auto& input, auto& output) {
            const auto signer = Signer(input);
            output = signer.signaturePreimage();
        });
}

void Entry::compile([[maybe_unused]] TWCoinType coin, const Data& txInputData, const std::vector<Data>& signatures,
                    [[maybe_unused]] const std::vector<PublicKey>& publicKeys, Data& dataOut) const {
    dataOut = txCompilerTemplate<Proto::SigningInput, Proto::SigningOutput>(
        txInputData, [&](const auto& input, auto& output) {
            const auto signer = Signer(input);
            if (signatures.size() != 1) {
                output.set_error(Common::Proto::Error_no_support_n2n);
                output.set_error_message(
                    Common::Proto::SigningError_Name(Common::Proto::Error_no_support_n2n));
                return;
            }
            output = signer.compile(signatures[0]);
        });
}
} // namespace TW::Tron
