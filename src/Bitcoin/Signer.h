// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#pragma once
#include "../proto/Bitcoin.pb.h"
#include "Data.h"
#include "CoinEntry.h"

#include <vector>
#include <optional>
#include <utility>

namespace TW::Bitcoin {

class Signer {
  public:
    Signer() = delete;

    /// Returns a transaction plan (utxo selection, fee estimation)
    static Proto::TransactionPlan plan(const Proto::SigningInput& input);

    /// Signs a Proto::SigningInput transaction
    static Proto::SigningOutput sign(const Proto::SigningInput& input, std::optional<SignaturePubkeyList> optionalExternalSigs = {});

    /// Collects pre-image hashes to be signed
    static Proto::PreSigningOutput preImageHashes(const Proto::SigningInput& input);

    /// Compiles a transaction with the given signatures and public keys.
    static Proto::SigningOutput compile(const Proto::SigningInput& input,
                                        const std::vector<Data>& signatures,
                                        const std::vector<PublicKey>& publicKeys);

    /// Plans a transaction via BitcoinV2 protocol (utxo selection, fee estimation).
    static Proto::TransactionPlan planAsV2(const Proto::SigningInput& input) noexcept;

    /// Signs a Proto::SigningInput transaction via BitcoinV2 protocol.
    static Proto::SigningOutput signAsV2(const Proto::SigningInput& input) noexcept;

    /// Signs `signing_v2` of `dataIn`, a `Proto::SigningInput` for `coin` that carries no private key,
    /// with `privateKey` via BitcoinV2 protocol. Returns nothing if the input does not parse, has no
    /// `signing_v2`, names another coin or carries a private key.
    static std::optional<BitcoinV2::Proto::SigningOutput> signAsV2WithPrivateKey(TWCoinType coin, const Data& dataIn, const PrivateKey& privateKey);

    /// `signAsV2WithPrivateKey` with the result set as `signing_result_v2` of the chain's own `Output`,
    /// for `CoinEntry::signWithPrivateKey`.
    template <typename Output>
    static void signWithPrivateKey(TWCoinType coin, const Data& dataIn, const PrivateKey& privateKey, Data& dataOut) {
        if (const auto outputV2 = signAsV2WithPrivateKey(coin, dataIn, privateKey)) {
            Output output;
            *output.mutable_signing_result_v2() = *outputV2;
            dataOut = data(output.SerializeAsString());
        }
    }

    /// Collects pre-image hashes to be signed via BitcoinV2 protocol.
    static Proto::PreSigningOutput preImageHashesAsV2(const Proto::SigningInput& input) noexcept;

    /// Compiles a transaction with the given signatures and public keys via BitcoinV2 protocol.
    static Proto::SigningOutput compileAsV2(const Proto::SigningInput& input,
                                            const std::vector<Data>& signatures,
                                            const std::vector<PublicKey>& publicKeys) noexcept;
};

} // namespace TW::Bitcoin
