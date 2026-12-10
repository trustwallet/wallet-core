// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#pragma once

#include "Data.h"
#include "../proto/Icon.pb.h"

#include <map>
#include <string>

namespace TW::Icon {

class Signer {
  public:
    /// Signs a Proto::SigningInput transaction
    static Proto::SigningOutput sign(const Proto::SigningInput& input);
  public:
    const Proto::SigningInput& input;

    /// Throws `std::invalid_argument` if `from_address` or `to_address` is not a valid ICON address.
    explicit Signer(const Proto::SigningInput& input);

    /// Signs an Icon transaction.
    Proto::SigningOutput sign() const;

    /// Signature pre-image.
    std::string preImage() const noexcept;

    /// Encodes a signed transaction as JSON.
    std::string encode(const Data& signature) const;

    TW::Data hashImage(const Data& image) const;

  private:
    std::map<std::string, std::string> parameters() const noexcept;
};

} // namespace TW::Icon
