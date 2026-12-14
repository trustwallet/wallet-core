// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
//

#include <TrustWalletCore/TWAnySigner.h>
#include <emscripten/bind.h>

#include "WasmData.h"
#include "Defer.h"
#include "Coin.h"
#include "generated/PrivateKey.h"

using namespace emscripten;

namespace TW::Wasm {

class AnySigner {
  public:
    static auto sign(const std::string& string, TWCoinType coin) {
        Data out;
        auto in = TW::data(string);
        defer { memzero(in.data(), in.size()); };
        TW::anyCoinSign(coin, in, out);
        return DataToVal(std::move(out));
    }

    /// Signs with a PrivateKey handle, so the key bytes never pass through JS.
    /// Returns null when the coin does not support it or the input already carries a key.
    static auto signWithPrivateKey(const std::string& string, TWCoinType coin, WasmPrivateKey* privateKey) {
        auto input = TW::data(string);
        defer { memzero(input.data(), input.size()); };
        return TWDataToVal(TWAnySignerSignWithPrivateKey(reinterpret_cast<TWData*>(&input), coin, privateKey->instance));
    }

    static auto supportsJSON(TWCoinType coin) {
        return TW::supportsJSONSigning(coin);
    }

    static auto plan(const std::string& string, TWCoinType coin) {
        Data out;
        auto in = TW::data(string);
        defer { memzero(in.data(), in.size()); };
        TW::anyCoinPlan(coin, in, out);
        return DataToVal(std::move(out));
    }
};

EMSCRIPTEN_BINDINGS(Wasm_TWAnySigner) {
    class_<AnySigner>("AnySigner")
        .class_function("sign", &AnySigner::sign)
        .class_function("signWithPrivateKey", &AnySigner::signWithPrivateKey, allow_raw_pointers())
        .class_function("plan", &AnySigner::plan)
        .class_function("supportsJSON", &AnySigner::supportsJSON);
}

} // namespace TW::Wasm
