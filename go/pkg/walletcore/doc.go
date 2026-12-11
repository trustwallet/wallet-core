// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

// Package walletcore provides Go bindings for Trust Wallet Core through cgo.
//
// Most files are generated from the C headers (see codegen/lib/go_helper.rb); the conventions below apply to them.
//
// # Objects
//
// Classes such as PrivateKey, HDWallet or StoredKey own a C object. Call Close when you are done with one so its
// secrets are wiped immediately; objects that are never closed are released by the garbage collector. Close may be
// called more than once, also concurrently, but must not run concurrently with other methods of the same object.
// Using a closed object, or passing one as an argument, panics.
//
// # Values
//
// TWData is []byte and TWString is string, both copied. A NULL result of a nullable function is nil (objects and
// byte slices) or the empty string, so a nullable string result cannot distinguish "empty" from "none". An empty
// string passed for a nullable string parameter means NULL. Strings are read by the C library up to the first NUL
// byte, so a NUL inside a passphrase or similar string silently truncates it.
//
// # Signing
//
// Sign, Plan, PreImageHashes and the Compile helpers take and return typed protobuf messages. An error reported
// inside the native output is returned as a *SigningError. The serialized input is wiped after the call, but secrets
// held in your own messages or returned as Go strings (for example a mnemonic) stay in the Go heap until collected.
package walletcore
