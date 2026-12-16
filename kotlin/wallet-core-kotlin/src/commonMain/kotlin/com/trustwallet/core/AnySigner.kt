// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package com.trustwallet.core

import com.squareup.wire.Message
import com.squareup.wire.ProtoAdapter

expect object AnySigner {

    fun sign(input: ByteArray, coin: CoinType): ByteArray

    /**
     * Signs [input] with [key] without copying the key bytes into Kotlin. Returns null if [coin]
     * does not support it or [input] already carries a private key.
     */
    fun signWithPrivateKey(input: ByteArray, coin: CoinType, key: PrivateKey): ByteArray?

    fun supportsJson(coin: CoinType): Boolean

    fun signJson(json: String, key: ByteArray, coin: CoinType): String?

    fun plan(input: ByteArray, coin: CoinType): ByteArray
}

fun <T : Message<T, *>> AnySigner.sign(input: Message<*, *>, coin: CoinType, adapter: ProtoAdapter<T>): T =
    adapter.decode(sign(input.encode(), coin))

fun <T : Message<T, *>> AnySigner.signWithPrivateKey(input: Message<*, *>, coin: CoinType, key: PrivateKey, adapter: ProtoAdapter<T>): T? =
    signWithPrivateKey(input.encode(), coin, key)?.let(adapter::decode)

fun <T : Message<T, *>> AnySigner.plan(input: Message<*, *>, coin: CoinType, adapter: ProtoAdapter<T>): T =
    adapter.decode(plan(input.encode(), coin))
