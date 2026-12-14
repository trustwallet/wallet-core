// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

import "mocha";
import { assert } from "chai";

function countOccurrences(needle: Uint8Array): number {
  const heap = new Uint8Array((globalThis as any).wasmMemory.buffer);
  let count = 0;
  for (let i = heap.indexOf(needle[0]); i !== -1 && i <= heap.length - needle.length; i = heap.indexOf(needle[0], i + 1)) {
    let j = 1;
    while (j < needle.length && heap[i + j] === needle[j]) j++;
    if (j === needle.length) count++;
  }
  return count;
}

describe("WASM memory hygiene", () => {
  it("exposes the module memory to the test", () => {
    assert.isDefined((globalThis as any).wasmMemory?.buffer);
  });

  it("leaves no secret copies in linear memory after the owners are deleted", () => {
    const { HDWallet, CoinType } = globalThis.core;

    const wallet = HDWallet.create(256, "");
    const key = wallet.getKeyForCoin(CoinType.ethereum);

    const secrets = {
      seed: wallet.seed(),
      entropy: wallet.entropy(),
      privateKey: key.data(),
      mnemonic: new TextEncoder().encode(wallet.mnemonic()),
    };

    key.delete();
    wallet.delete();

    for (const [name, bytes] of Object.entries(secrets)) {
      assert.isAbove(bytes.length, 0, name);
      assert.equal(countOccurrences(bytes), 0, `${name} left in WASM linear memory`);
    }
  });
});
