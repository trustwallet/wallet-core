// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore_test

import (
	"bytes"
	"encoding/hex"
	"testing"

	"trustwallet.ghe.com/trustwallet/wallet-core-go/pkg/walletcore"
)

// Private key 1: its public key is the secp256k1 generator point.
const (
	privateKeyOne            = "0000000000000000000000000000000000000000000000000000000000000001"
	publicKeyOneCompressed   = "0279be667ef9dcbbac55a06295ce870b07029bfcdb2dce28d959f2815b16f81798"
	publicKeyOneUncompressed = "0479be667ef9dcbbac55a06295ce870b07029bfcdb2dce28d959f2815b16f81798483ada7726a3c4655da4fbfc0e1108a8fd17b448a68554199c47d08ffb10d4b8"
)

func mustHex(t *testing.T, s string) []byte {
	t.Helper()
	b, err := hex.DecodeString(s)
	if err != nil {
		t.Fatalf("invalid hex %q: %v", s, err)
	}
	return b
}

func TestPrivateKeyPublicKey(t *testing.T) {
	key := walletcore.NewPrivateKeyWithData(mustHex(t, privateKeyOne))
	if key == nil {
		t.Fatal("NewPrivateKeyWithData returned nil")
	}
	defer key.Close()

	if got := key.Data(); !bytes.Equal(got, mustHex(t, privateKeyOne)) {
		t.Errorf("Data() = %x", got)
	}

	compressed := key.GetPublicKeySecp256k1(true)
	defer compressed.Close()
	if got := compressed.Data(); !bytes.Equal(got, mustHex(t, publicKeyOneCompressed)) {
		t.Errorf("compressed public key = %x", got)
	}

	uncompressed := key.GetPublicKeySecp256k1(false)
	defer uncompressed.Close()
	if got := uncompressed.Data(); !bytes.Equal(got, mustHex(t, publicKeyOneUncompressed)) {
		t.Errorf("uncompressed public key = %x", got)
	}
}

func TestPrivateKeyValidation(t *testing.T) {
	if !walletcore.PrivateKeyIsValid(mustHex(t, privateKeyOne), walletcore.CurveSECP256k1) {
		t.Error("private key 1 should be valid")
	}
	// The zero key is not a valid secp256k1 private key.
	if walletcore.PrivateKeyIsValid(make([]byte, 32), walletcore.CurveSECP256k1) {
		t.Error("zero key should be invalid")
	}
	// Wrong length: NULL is returned by the constructor, which is nil in Go.
	if key := walletcore.NewPrivateKeyWithData([]byte{1, 2, 3}); key != nil {
		key.Close()
		t.Error("expected nil for invalid key data")
	}
}
