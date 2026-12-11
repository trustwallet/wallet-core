// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore

// libstdc++ and the unwinder are bundled into the archive by the release build.

// #cgo LDFLAGS: ${SRCDIR}/native/libwalletcore_linux_amd64.a -lm -ldl -lpthread
import "C"
