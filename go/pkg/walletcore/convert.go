// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore

// #include "TWData.h"
// #include "TWString.h"
import "C"

import "unsafe"

// twNewData copies b into a new TWData. The caller must release it with twDeleteData.
func twNewData(b []byte) unsafe.Pointer {
	var zero byte
	p := &zero
	if len(b) > 0 {
		p = &b[0]
	}
	return C.TWDataCreateWithBytes((*C.uint8_t)(unsafe.Pointer(p)), C.size_t(len(b)))
}

// twNewDataOptional is like twNewData but maps a nil slice to NULL.
func twNewDataOptional(b []byte) unsafe.Pointer {
	if b == nil {
		return nil
	}
	return twNewData(b)
}

// twDeleteData releases a TWData created by twNewData. NULL is ignored.
func twDeleteData(d unsafe.Pointer) {
	if d != nil {
		C.TWDataDelete(d)
	}
}

// twDataToBytes copies a TWData into a Go slice and releases it. NULL becomes nil.
func twDataToBytes(d unsafe.Pointer) []byte {
	if d == nil {
		return nil
	}
	defer C.TWDataDelete(d)
	n := int(C.TWDataSize(d))
	if n == 0 {
		return []byte{}
	}
	return C.GoBytes(unsafe.Pointer(C.TWDataBytes(d)), C.int(n))
}

// twNewString copies s into a new TWString. The caller must release it with twDeleteString.
func twNewString(s string) unsafe.Pointer {
	var zero byte
	p := &zero
	if len(s) > 0 {
		p = unsafe.StringData(s)
	}
	return C.TWStringCreateWithRawBytes((*C.uint8_t)(unsafe.Pointer(p)), C.size_t(len(s)))
}

// twNewStringOptional is like twNewString but maps the empty string to NULL.
func twNewStringOptional(s string) unsafe.Pointer {
	if s == "" {
		return nil
	}
	return twNewString(s)
}

// twDeleteString releases a TWString created by twNewString. NULL is ignored.
func twDeleteString(s unsafe.Pointer) {
	if s != nil {
		C.TWStringDelete(s)
	}
}

// twStringToGo copies a TWString into a Go string and releases it. NULL becomes "".
func twStringToGo(s unsafe.Pointer) string {
	if s == nil {
		return ""
	}
	defer C.TWStringDelete(s)
	return C.GoStringN(C.TWStringUTF8Bytes(s), C.int(C.TWStringSize(s)))
}
