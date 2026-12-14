// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore_test

import (
	"bufio"
	"crypto/sha256"
	"encoding/hex"
	"io"
	"os"
	"path/filepath"
	"runtime"
	"strings"
	"testing"
)

// TestNativeLibraryChecksum checks the static library linked into this package against native/SHA256SUMS,
// the checksums published with the wallet-core release the bindings were generated from.
// The file is absent in a development checkout, where the test is skipped.
func TestNativeLibraryChecksum(t *testing.T) {
	sums, err := os.Open(filepath.Join("native", "SHA256SUMS"))
	if os.IsNotExist(err) {
		t.Skip("native/SHA256SUMS not present (development build)")
	}
	if err != nil {
		t.Fatal(err)
	}
	defer sums.Close()

	name := "libwalletcore_" + runtime.GOOS + "_" + runtime.GOARCH + ".a"
	want := ""
	scanner := bufio.NewScanner(sums)
	for scanner.Scan() {
		fields := strings.Fields(scanner.Text())
		if len(fields) == 2 && fields[1] == name {
			want = fields[0]
		}
	}
	if want == "" {
		t.Fatalf("no checksum for %s in native/SHA256SUMS", name)
	}

	lib, err := os.Open(filepath.Join("native", name))
	if err != nil {
		t.Fatal(err)
	}
	defer lib.Close()
	hash := sha256.New()
	if _, err := io.Copy(hash, lib); err != nil {
		t.Fatal(err)
	}
	if got := hex.EncodeToString(hash.Sum(nil)); got != want {
		t.Fatalf("%s: sha256 %s, want %s: the library does not match the release", name, got, want)
	}
}
