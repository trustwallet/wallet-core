import "mocha";
import { initWasm } from "../dist";

before(async () => {
  const NativeMemory = WebAssembly.Memory;
  WebAssembly.Memory = function (this: unknown, ...args: ConstructorParameters<typeof NativeMemory>) {
    const memory = new NativeMemory(...args);
    globalThis.wasmMemory = memory;
    return memory;
  } as unknown as typeof WebAssembly.Memory;

  globalThis.mnemonic =
    "team engine square letter hero song dizzy scrub tornado fabric divert saddle";
  globalThis.password = "password";
  globalThis.core = await initWasm();
  WebAssembly.Memory = NativeMemory;
});
