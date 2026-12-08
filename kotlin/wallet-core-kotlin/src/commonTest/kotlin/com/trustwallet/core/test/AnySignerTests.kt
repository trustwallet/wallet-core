// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package com.trustwallet.core.test

import com.trustwallet.core.AnySigner
import com.trustwallet.core.CoinType
import com.trustwallet.core.LibLoader
import com.trustwallet.core.PrivateKey
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNull

class AnySignerTests {

    init {
        LibLoader.loadLibrary()
    }

    private fun String.decodeHex(): ByteArray = chunked(2).map { it.toInt(16).toByte() }.toByteArray()

    private fun ByteArray.encodeHex(): String = joinToString("") { (it.toInt() and 0xff).toString(16).padStart(2, '0') }

    // Ethereum.Proto.SigningInput of a legacy transfer, without a private key.
    private val transferInput =
        "0a0101120109220504a817c8002a025208422a307833353335333533353335333533353335333533353335333533353335333533353335333533353335520c0a0a0a080de0b6b3a7640000".decodeHex()

    @Test
    fun testSignWithPrivateKey() {
        val key = PrivateKey("4646464646464646464646464646464646464646464646464646464646464646".decodeHex())

        val output = AnySigner.signWithPrivateKey(transferInput, CoinType.Ethereum, key)!!

        // Ethereum.Proto.SigningOutput: field 1 (encoded) holds the signed transaction.
        val encoded =
            "f86c098504a817c800825208943535353535353535353535353535353535353535880de0b6b3a76400008025a028ef61340bd939bc2195fe537567866003e1a15d3c71ff63e1590620aa636276a067cbe9d8997f761aecb703304b3800ccf555c9f3dc64214b297fb1966a3b6d83"
        assertEquals("0a6e$encoded", output.encodeHex().substring(0, 4 + encoded.length))
    }

    @Test
    fun testSignWithPrivateKeyRefusesUnsupportedCoin() {
        val key = PrivateKey("4646464646464646464646464646464646464646464646464646464646464646".decodeHex())
        assertNull(AnySigner.signWithPrivateKey(transferInput, CoinType.Cosmos, key))
    }
}
