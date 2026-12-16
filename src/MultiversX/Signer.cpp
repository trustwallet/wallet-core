// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include "Signer.h"
#include "Address.h"
#include "HexCoding.h"
#include "Serialization.h"
#include "TransactionFactory.h"

#include "SignJSON.h"

namespace TW::MultiversX {

Proto::SigningOutput Signer::sign(const Proto::SigningInput& input) {
    TransactionFactory factory;

    auto privateKey = PrivateKey(input.private_key(), TWCurveED25519);
    auto signableAsData = buildUnsignedTxBytes(input);
    auto signature = privateKey.sign(signableAsData);

    return buildSigningOutput(input, signature);
}

Result<std::string> Signer::signJSON(const std::string& json, const Data& key) {
    return signJSONInput<Proto::SigningInput, Proto::SigningOutput>(
        json, key, [](const Proto::SigningInput& input) { return Signer::sign(input); },
        [](const Proto::SigningOutput& output) { return output.encoded(); });
}

Data Signer::buildUnsignedTxBytes(const Proto::SigningInput &input) {
    TransactionFactory factory;
    auto transaction = factory.create(input);
    auto signableAsString = serializeTransaction(transaction);

    auto signableAsData = TW::data(signableAsString);
    return signableAsData;
}

Proto::SigningOutput Signer::buildSigningOutput(const Proto::SigningInput &input, const Data &signature) {
    TransactionFactory factory;

    auto transaction = factory.create(input);
    auto encodedSignature = hex(signature);
    auto encoded = serializeSignedTransaction(transaction, encodedSignature);

    auto protoOutput = Proto::SigningOutput();
    protoOutput.set_signature(encodedSignature);
    protoOutput.set_encoded(encoded);
    return protoOutput;
}

} // namespace TW::MultiversX
