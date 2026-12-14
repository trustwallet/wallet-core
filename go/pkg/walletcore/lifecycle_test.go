// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore_test

import (
	"runtime"
	"sync"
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

func mustPanic(t *testing.T, what string, f func()) {
	t.Helper()
	defer func() {
		if recover() == nil {
			t.Errorf("%s: expected a panic", what)
		}
	}()
	f()
}

// A closed object must fail with a recoverable Go panic, never reach C with a NULL pointer (SIGSEGV).
func TestUseAfterClosePanics(t *testing.T) {
	key := walletcore.NewPrivateKeyWithData(mustHex(t, privateKeyOne))
	pub := key.GetPublicKeySecp256k1(true)
	key.Close()
	pub.Close()

	mustPanic(t, "method on a closed object", func() { key.Data() })
	mustPanic(t, "closed object as an argument", func() {
		walletcore.NewAnyAddressWithPublicKey(pub, walletcore.CoinTypeBitcoin)
	})
	mustPanic(t, "closed key for AnySignerSignWithPrivateKey", func() {
		walletcore.AnySignerSignWithPrivateKey(nil, walletcore.CoinTypeEthereum, key)
	})
}

// Concurrent Close calls must release the C object exactly once.
func TestConcurrentCloseIsSafe(t *testing.T) {
	data := mustHex(t, privateKeyOne)
	for i := 0; i < 200; i++ {
		key := walletcore.NewPrivateKeyWithData(data)
		var wg sync.WaitGroup
		for j := 0; j < 16; j++ {
			wg.Add(1)
			go func() {
				defer wg.Done()
				key.Close()
			}()
		}
		wg.Wait()
	}
}
