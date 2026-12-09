// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore_test

import (
	"testing"

	"trustwallet.ghe.com/trustwallet/wallet-core-go/pkg/walletcore"
)

func TestAnyAddressDerivation(t *testing.T) {
	key := walletcore.NewPrivateKeyWithData(mustHex(t, privateKeyOne))
	defer key.Close()

	tests := []struct {
		name string
		coin walletcore.CoinType
		want string
	}{
		{"bitcoin", walletcore.CoinTypeBitcoin, "bc1qw508d6qejxtdg4y5r3zarvary0c5xw7kv8f3t4"},
		{"ethereum", walletcore.CoinTypeEthereum, "0x7E5F4552091A69125d5DfCb7b8C2659029395Bdf"},
	}
	for _, tc := range tests {
		t.Run(tc.name, func(t *testing.T) {
			pub := key.GetPublicKey(tc.coin)
			defer pub.Close()
			addr := walletcore.NewAnyAddressWithPublicKey(pub, tc.coin)
			defer addr.Close()
			if got := addr.Description(); got != tc.want {
				t.Errorf("address = %q, want %q", got, tc.want)
			}
			if addr.Coin() != tc.coin {
				t.Errorf("coin = %v, want %v", addr.Coin(), tc.coin)
			}
		})
	}
}

func TestAnyAddressValidation(t *testing.T) {
	if !walletcore.AnyAddressIsValid("0x7E5F4552091A69125d5DfCb7b8C2659029395Bdf", walletcore.CoinTypeEthereum) {
		t.Error("valid Ethereum address rejected")
	}
	if walletcore.AnyAddressIsValid("not-an-address", walletcore.CoinTypeEthereum) {
		t.Error("invalid Ethereum address accepted")
	}
	// NULL from the constructor is nil in Go.
	if addr := walletcore.NewAnyAddressWithString("not-an-address", walletcore.CoinTypeBitcoin); addr != nil {
		addr.Close()
		t.Error("expected nil for invalid address")
	}
}
