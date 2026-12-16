// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#pragma once

#include "CoinEntry.h"
#include "SignJSON.h"

namespace TW::Rust {

class RustCoinEntry : public CoinEntry {
public:
    ~RustCoinEntry() noexcept override = default;
    bool validateAddress(TWCoinType coin, const std::string& address, const PrefixVariant& addressPrefix) const override;
    std::string normalizeAddress(TWCoinType coin, const std::string& address) const override;
    std::string deriveAddress(TWCoinType coin, const PublicKey& publicKey, TWDerivation derivation, const PrefixVariant& addressPrefix) const override;
    Data addressToData(TWCoinType coin, const std::string& address) const override;
    void sign(TWCoinType coin, const Data& dataIn, Data& dataOut) const override;
    void signWithPrivateKey(TWCoinType coin, const Data& dataIn, const PrivateKey& privateKey, Data& dataOut) const override;

    Data preImageHashes(TWCoinType coin, const Data& txInputData) const override;
    void compile(TWCoinType coin, const Data& txInputData, const std::vector<Data>& signatures, const std::vector<PublicKey>& publicKeys, Data& dataOut) const override;
};

class RustCoinEntryWithSignJSON: public RustCoinEntry {
public:
    ~RustCoinEntryWithSignJSON() noexcept override = default;

protected:
    /// Helper for [`Entry::signJSON`]: signs the JSON input through `Entry::sign` and maps the output.
    template <typename Input, typename Output>
    Result<std::string> signJSONHelper(TWCoinType coin, const std::string &json, const Data &key,
                                       SignJSONOutputHandler<Output> mapOutput) const {
        const auto signInput = [this, coin](const Input& input) {
            Data dataOut;
            sign(coin, data(input.SerializeAsString()), dataOut);
            Output output;
            if (dataOut.empty() || !output.ParseFromArray(dataOut.data(), static_cast<int>(dataOut.size()))) {
                output.set_error(Common::Proto::Error_general);
            }
            return output;
        };
        return signJSONInput<Input, Output>(json, key, signInput, mapOutput);
    }
};

} // namespace TW::Rust
