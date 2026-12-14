// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

// Package native holds the C headers and the static library that cgo links (build artifacts, not tracked).
// It is imported by walletcore only so that `go mod vendor` copies this directory.
package native
