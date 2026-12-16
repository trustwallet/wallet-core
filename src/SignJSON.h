// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#pragma once

#include "Data.h"
#include "Result.h"
#include "proto/Common.pb.h"

#include <google/protobuf/util/json_util.h>

#include <functional>
#include <string>

namespace TW {

template <typename Output>
using SignJSONOutputHandler = std::function<std::string(const Output&)>;

/// Fails if the JSON does not parse, signing reports an error, or the mapped output is empty.
template <typename Input, typename Output>
Result<std::string> signJSONInput(const std::string& json, const Data& key,
                                  const std::function<Output(const Input&)>& sign,
                                  const SignJSONOutputHandler<Output>& mapOutput) {
    Input input;
    if (!google::protobuf::util::JsonStringToMessage(json, &input).ok()) {
        return Result<std::string>::failure("Invalid JSON input");
    }
    input.set_private_key(key.data(), key.size());

    const auto output = sign(input);
    if (output.error() != Common::Proto::OK) {
        return Result<std::string>::failure(std::string(output.error_message()));
    }
    auto encoded = mapOutput(output);
    if (encoded.empty()) {
        return Result<std::string>::failure("Empty signing output");
    }
    return Result<std::string>::success(std::move(encoded));
}

} // namespace TW
