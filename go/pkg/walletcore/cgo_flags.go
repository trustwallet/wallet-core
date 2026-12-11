// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore

// The C headers (TW*.h) and the static library live in native/ (build artifacts, not tracked).

// #cgo CFLAGS: -I${SRCDIR}/native
import "C"

// Makes `go mod vendor` include native/ (headers and the static library).
import _ "trustwallet.ghe.com/trustwallet/wallet-core-go/pkg/walletcore/native"
