// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore

// #cgo LDFLAGS: ${SRCDIR}/native/libwalletcore_darwin_arm64.a -lc++ -framework CoreFoundation -framework Security -liconv
import "C"
