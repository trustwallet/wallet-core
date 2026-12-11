// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
//

#include "WasmData.h"
#include "Defer.h"

using namespace emscripten;

namespace TW::Wasm {

auto DataToVal(Data&& data) -> val {
    Data local = std::move(data);
    defer {
        memzero(local.data(), local.size());
    };
    auto view = val(typed_memory_view(local.size(), local.data()));
    auto jsArray = val::global("Uint8Array").new_(local.size());
    jsArray.call<void>("set", view);
    return jsArray;
}

auto TWDataToVal(TWData* _Nullable data) -> val {
    if (data == nullptr) {
        return val::null();
    }
    defer {
        TWDataDelete(data);
    };
    auto* v = const_cast<Data*>(reinterpret_cast<const Data*>(data));
    return DataToVal(std::move(*v));
}

} // namespace TW::Wasm
