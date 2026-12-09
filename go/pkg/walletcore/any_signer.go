// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore

// TWAnySigner has no TW_EXPORT markers in its header, so it is not generated.

// #include "TWAnySigner.h"
import "C"

import (
	"errors"
	"runtime"

	"google.golang.org/protobuf/proto"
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
	res := C.TWAnySignerSignWithPrivateKey(cInput, C.enum_TWCoinType(coin), key.ptr)
	runtime.KeepAlive(key)
	return twDataToBytes(res)
}

// ptrMessage constrains PO to be a pointer to O that is a protobuf message.
type ptrMessage[O any] interface {
	*O
	proto.Message
}

// ErrNilOutput is returned when the native library returns no output.
var ErrNilOutput = errors.New("walletcore: native call returned no output")

func marshal(input proto.Message) ([]byte, error) {
	return proto.Marshal(input)
}

func unmarshal[O any, PO ptrMessage[O]](data []byte) (*O, error) {
	if data == nil {
		return nil, ErrNilOutput
	}
	out := new(O)
	if err := proto.Unmarshal(data, PO(out)); err != nil {
		return nil, err
	}
	return out, nil
}

// Sign signs a transaction described by a typed `SigningInput` message and returns the typed `SigningOutput`:
//
//	out, err := walletcore.Sign[bitcoin.SigningOutput](coin, input)
func Sign[O any, PO ptrMessage[O]](coin CoinType, input proto.Message) (*O, error) {
	data, err := marshal(input)
	if err != nil {
		return nil, err
	}
	return unmarshal[O, PO](AnySignerSign(data, coin))
}

// Plan returns the typed transaction plan for a typed `SigningInput` (UTXO chains).
func Plan[O any, PO ptrMessage[O]](coin CoinType, input proto.Message) (*O, error) {
	data, err := marshal(input)
	if err != nil {
		return nil, err
	}
	return unmarshal[O, PO](AnySignerPlan(data, coin))
}

// SignWithPrivateKey signs a typed `SigningInput` with a private key object.
func SignWithPrivateKey[O any, PO ptrMessage[O]](coin CoinType, input proto.Message, key *PrivateKey) (*O, error) {
	data, err := marshal(input)
	if err != nil {
		return nil, err
	}
	return unmarshal[O, PO](AnySignerSignWithPrivateKey(data, coin, key))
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
	data, err := marshal(input)
	if err != nil {
		return nil, err
	}
	return unmarshal[O, PO](TransactionCompilerPreImageHashes(coin, data))
}

// CompileWithSignatures builds the typed `SigningOutput` from external signatures and public keys.
func CompileWithSignatures[O any, PO ptrMessage[O]](coin CoinType, input proto.Message, signatures, publicKeys [][]byte) (*O, error) {
	data, err := marshal(input)
	if err != nil {
		return nil, err
	}
	sigs, keys := dataVectorOf(signatures), dataVectorOf(publicKeys)
	defer sigs.Close()
	defer keys.Close()
	return unmarshal[O, PO](TransactionCompilerCompileWithSignatures(coin, data, sigs, keys))
}

// CompileWithSignaturesAndPubKeyType is like CompileWithSignatures with an explicit public key type.
func CompileWithSignaturesAndPubKeyType[O any, PO ptrMessage[O]](coin CoinType, input proto.Message, signatures, publicKeys [][]byte, pubKeyType PublicKeyType) (*O, error) {
	data, err := marshal(input)
	if err != nil {
		return nil, err
	}
	sigs, keys := dataVectorOf(signatures), dataVectorOf(publicKeys)
	defer sigs.Close()
	defer keys.Close()
	return unmarshal[O, PO](TransactionCompilerCompileWithSignaturesAndPubKeyType(coin, data, sigs, keys, pubKeyType))
}
