// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
//

#include "WasmString.h"
#include "Defer.h"

namespace TW::Wasm {

auto TWStringToVal(TWString *_Nullable string) -> emscripten::val {
    if (string == nullptr) {
        return emscripten::val::null();
    }
    defer {
        TWStringDelete(string);
    };
    auto* s = reinterpret_cast<const std::string*>(string);
    auto view = emscripten::val(emscripten::typed_memory_view(s->size(), reinterpret_cast<const uint8_t*>(s->data())));
    auto bytes = emscripten::val::global("Uint8Array").new_(view);
    auto result = emscripten::val::global("TextDecoder").new_().call<emscripten::val>("decode", bytes);
    bytes.call<void>("fill", emscripten::val(0));
    return result;
}

} // namespace TW::Wasm
