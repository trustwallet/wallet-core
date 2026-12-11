// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore_test

import (
	"testing"

	"trustwallet.ghe.com/trustwallet/wallet-core-go/pkg/walletcore"
)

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
