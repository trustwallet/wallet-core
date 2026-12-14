import "mocha";
import { initWasm } from "../dist";

before(async () => {
  const nativeInstantiate = WebAssembly.instantiate;
  (WebAssembly as any).instantiate = async function (...args: any[]) {
    const result = await (nativeInstantiate as any).apply(WebAssembly, args);
    const instance = result.instance ?? result;
    globalThis.wasmMemory ??= instance.exports.memory;
    return result;
  };
  globalThis.mnemonic =
    "team engine square letter hero song dizzy scrub tornado fabric divert saddle";
  globalThis.password = "password";
  globalThis.core = await initWasm();
  WebAssembly.instantiate = nativeInstantiate;
});
