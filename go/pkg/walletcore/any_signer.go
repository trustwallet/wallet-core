// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore

// TWAnySigner has no TW_EXPORT markers in its header, so it is not generated.

// #include "TWAnySigner.h"
import "C"

import (
	"errors"
	"fmt"
	"runtime"

	"google.golang.org/protobuf/proto"
	"google.golang.org/protobuf/reflect/protoreflect"
)

// AnySignerSign signs a transaction given a serialized `SigningInput` and returns the serialized `SigningOutput`.
func AnySignerSign(input []byte, coin CoinType) []byte {
	cInput := twNewData(input)
	defer twDeleteData(cInput)
	return twDataToBytes(C.TWAnySignerSign(cInput, C.enum_TWCoinType(coin)))
}

// AnySignerSignJSON signs a transaction given as JSON with a private key.
func AnySignerSignJSON(json string, key []byte, coin CoinType) string {
	cJSON := twNewString(json)
	defer twDeleteString(cJSON)
	cKey := twNewData(key)
	defer twDeleteData(cKey)
	return twStringToGo(C.TWAnySignerSignJSON(cJSON, cKey, C.enum_TWCoinType(coin)))
}

// AnySignerSupportsJSON reports whether the coin supports signing from JSON.
func AnySignerSupportsJSON(coin CoinType) bool {
	return bool(C.TWAnySignerSupportsJSON(C.enum_TWCoinType(coin)))
}

// AnySignerPlan returns the serialized transaction plan for a serialized `SigningInput`.
func AnySignerPlan(input []byte, coin CoinType) []byte {
	cInput := twNewData(input)
	defer twDeleteData(cInput)
	return twDataToBytes(C.TWAnySignerPlan(cInput, C.enum_TWCoinType(coin)))
}

// AnySignerSignWithPrivateKey signs with a private key object. It returns nil if signing is not supported.
func AnySignerSignWithPrivateKey(input []byte, coin CoinType, key *PrivateKey) []byte {
	cInput := twNewData(input)
	defer twDeleteData(cInput)
	if key.ptr == nil {
		panic("walletcore: closed PrivateKey passed as key")
	}
	res := C.TWAnySignerSignWithPrivateKey(cInput, C.enum_TWCoinType(coin), key.ptr)
	runtime.KeepAlive(key)
	return twDataToBytes(res)
}

// ptrMessage constrains PO to be a pointer to O that is a protobuf message.
type ptrMessage[O any] interface {
	*O
	proto.Message
}

// ErrNilOutput is returned when the native library returns no output (NULL or empty), e.g. when the transaction
// compiler fails or the coin does not support planning.
var ErrNilOutput = errors.New("walletcore: native call returned no output")

// SigningError is returned by the typed helpers when the native library reports a failure inside its output
// message (the `error` / `error_message` fields), e.g. an invalid private key or an unsupported transaction.
type SigningError struct {
	Code    int32  // numeric value of the `error` enum
	Name    string // name of the `error` enum value, e.g. "Error_invalid_private_key"
	Message string // the `error_message` field, if any
}

func (e *SigningError) Error() string {
	if e.Message != "" {
		return fmt.Sprintf("walletcore: signing failed: %s (%d): %s", e.Name, e.Code, e.Message)
	}
	return fmt.Sprintf("walletcore: signing failed: %s (%d)", e.Name, e.Code)
}

// outputError extracts a SigningError from an output message that has a non-zero enum field `error`.
// Outputs without such a field are never an error.
func outputError(msg proto.Message) error {
	m := msg.ProtoReflect()
	fields := m.Descriptor().Fields()
	fd := fields.ByName("error")
	if fd == nil || fd.Kind() != protoreflect.EnumKind || fd.IsList() {
		return nil
	}
	number := m.Get(fd).Enum()
	if number == 0 {
		return nil
	}
	e := &SigningError{Code: int32(number), Name: fmt.Sprint(number)}
	if v := fd.Enum().Values().ByNumber(number); v != nil {
		e.Name = string(v.Name())
	}
	if mf := fields.ByName("error_message"); mf != nil && mf.Kind() == protoreflect.StringKind {
		e.Message = m.Get(mf).String()
	}
	return e
}

// call marshals input, runs the native function on the serialized bytes and decodes the typed output.
// The serialized input may contain a private key, so the Go copy is wiped before returning (the caller's own
// input message is not touched).
func call[O any, PO ptrMessage[O]](input proto.Message, native func([]byte) []byte) (*O, error) {
	data, err := proto.Marshal(input)
	if err != nil {
		return nil, err
	}
	defer clear(data)

	raw := native(data)
	if len(raw) == 0 {
		return nil, ErrNilOutput
	}
	out := new(O)
	if err := proto.Unmarshal(raw, PO(out)); err != nil {
		return nil, err
	}
	if err := outputError(PO(out)); err != nil {
		return nil, err
	}
	return out, nil
}

// Sign signs a transaction described by a typed `SigningInput` message and returns the typed `SigningOutput`.
// An error reported by the native library inside the output is returned as a *SigningError:
//
//	out, err := walletcore.Sign[bitcoin.SigningOutput](coin, input)
func Sign[O any, PO ptrMessage[O]](coin CoinType, input proto.Message) (*O, error) {
	return call[O, PO](input, func(data []byte) []byte { return AnySignerSign(data, coin) })
}

// Plan returns the typed transaction plan for a typed `SigningInput` (UTXO chains).
func Plan[O any, PO ptrMessage[O]](coin CoinType, input proto.Message) (*O, error) {
	return call[O, PO](input, func(data []byte) []byte { return AnySignerPlan(data, coin) })
}

// SignWithPrivateKey signs a typed `SigningInput` with a private key object.
func SignWithPrivateKey[O any, PO ptrMessage[O]](coin CoinType, input proto.Message, key *PrivateKey) (*O, error) {
	return call[O, PO](input, func(data []byte) []byte { return AnySignerSignWithPrivateKey(data, coin, key) })
}

func dataVectorOf(items [][]byte) *DataVector {
	v := NewDataVector()
	for _, item := range items {
		v.Add(item)
	}
	return v
}

// PreImageHashes returns the typed `PreSigningOutput` with the hashes to sign for a typed `SigningInput`.
func PreImageHashes[O any, PO ptrMessage[O]](coin CoinType, input proto.Message) (*O, error) {
	return call[O, PO](input, func(data []byte) []byte { return TransactionCompilerPreImageHashes(coin, data) })
}

// CompileWithSignatures builds the typed `SigningOutput` from external signatures and public keys.
func CompileWithSignatures[O any, PO ptrMessage[O]](coin CoinType, input proto.Message, signatures, publicKeys [][]byte) (*O, error) {
	sigs, keys := dataVectorOf(signatures), dataVectorOf(publicKeys)
	defer sigs.Close()
	defer keys.Close()
	return call[O, PO](input, func(data []byte) []byte {
		return TransactionCompilerCompileWithSignatures(coin, data, sigs, keys)
	})
}

// CompileWithSignaturesAndPubKeyType is like CompileWithSignatures with an explicit public key type.
func CompileWithSignaturesAndPubKeyType[O any, PO ptrMessage[O]](coin CoinType, input proto.Message, signatures, publicKeys [][]byte, pubKeyType PublicKeyType) (*O, error) {
	sigs, keys := dataVectorOf(signatures), dataVectorOf(publicKeys)
	defer sigs.Close()
	defer keys.Close()
	return call[O, PO](input, func(data []byte) []byte {
		return TransactionCompilerCompileWithSignaturesAndPubKeyType(coin, data, sigs, keys, pubKeyType)
	})
}
