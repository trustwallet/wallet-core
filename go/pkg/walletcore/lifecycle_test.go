// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore_test

import (
	"runtime"
	"testing"

	"trustwallet.ghe.com/trustwallet/wallet-core-go/pkg/walletcore"
)

func TestCloseIsIdempotent(t *testing.T) {
	key := walletcore.NewPrivateKeyWithData(mustHex(t, privateKeyOne))
	key.Close()
	key.Close() // must not double free

	var nilKey *walletcore.PrivateKey
	nilKey.Close() // nil receiver is a no-op
}

// Objects that are never closed must be released by the garbage collector without crashing.
func TestUnclosedObjectsAreCollected(t *testing.T) {
	data := mustHex(t, privateKeyOne)
	for i := 0; i < 20000; i++ {
		key := walletcore.NewPrivateKeyWithData(data)
		pub := key.GetPublicKeySecp256k1(true)
		if len(pub.Data()) != 33 {
			t.Fatal("unexpected public key size")
		}
		if i%5000 == 0 {
			runtime.GC()
		}
	}
	runtime.GC()
}
