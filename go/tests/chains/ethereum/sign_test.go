// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package ethereum_test

import (
	"encoding/hex"
	"errors"
	"math/big"
	"testing"

	"trustwallet.ghe.com/trustwallet/wallet-core-go/pkg/protos/ethereum"
	"trustwallet.ghe.com/trustwallet/wallet-core-go/pkg/walletcore"
)

func bigEndian(v uint64) []byte {
	return new(big.Int).SetUint64(v).Bytes()
}

// ERC20 (DAI) transfer, mirrors the C++ test TWAnySignerEthereum.SignERC20TransferAsERC20.
// Successfully broadcasted tx - https://etherscan.io/tx/0x199a7829fc5149e49b452c2cab76d8fa5a9682fee6e4891b8acb697ac142513e
func TestSignERC20Transfer(t *testing.T) {
	key, err := hex.DecodeString("608dcb1742bb3fb7aec002074e3420e4fab7d00cced79ccdac53ed5b27138151")
	if err != nil {
		t.Fatal(err)
	}
	amount, _ := new(big.Int).SetString("2000000000000000000", 10)

	input := &ethereum.SigningInput{
		ChainId:    bigEndian(1),
		Nonce:      bigEndian(0),
		GasPrice:   bigEndian(42000000000),
		GasLimit:   bigEndian(78009),
		ToAddress:  "0x6b175474e89094c44da98b954eedeac495271d0f",
		PrivateKey: key,
		Transaction: &ethereum.Transaction{
			TransactionOneof: &ethereum.Transaction_Erc20Transfer{
				Erc20Transfer: &ethereum.Transaction_ERC20Transfer{
					To:     "0x5322b34c88ed0691971bf52a7047448f0f4efc84",
					Amount: amount.Bytes(),
				},
			},
		},
	}

	out, err := walletcore.Sign[ethereum.SigningOutput](walletcore.CoinTypeEthereum, input)
	if err != nil {
		t.Fatalf("Sign: %v", err)
	}

	const want = "f8aa808509c7652400830130b9946b175474e89094c44da98b954eedeac495271d0f80b844a9059cbb0000000000000000000000005322b34c88ed0691971bf52a7047448f0f4efc840000000000000000000000000000000000000000000000001bc16d674ec8000025a0724c62ad4fbf47346b02de06e603e013f26f26b56fdc0be7ba3d6273401d98cea0032131cae15da7ddcda66963e8bef51ca0d9962bfef0547d3f02597a4a58c931"
	if got := hex.EncodeToString(out.GetEncoded()); got != want {
		t.Errorf("encoded = %s\nwant      %s", got, want)
	}
	if out.GetError() != 0 {
		t.Errorf("unexpected signing error %v: %s", out.GetError(), out.GetErrorMessage())
	}
}

// An error reported inside the native output must surface as a *SigningError, not as a nil error.
func TestSignReportsSigningError(t *testing.T) {
	out, err := walletcore.Sign[ethereum.SigningOutput](walletcore.CoinTypeEthereum, &ethereum.SigningInput{})
	if out != nil {
		t.Errorf("expected no output, got %v", out)
	}
	var signingErr *walletcore.SigningError
	if !errors.As(err, &signingErr) {
		t.Fatalf("expected *SigningError, got %v", err)
	}
	if signingErr.Code == 0 || signingErr.Name == "" {
		t.Errorf("unexpected signing error %+v", signingErr)
	}
}
