package com.trustwallet.core.test

import com.trustwallet.core.HDWallet
import com.trustwallet.core.LibLoader
import java.security.Security

/**
 * Runs in a separate JVM started by [RandomFailureTests], because a correct fix terminates the process.
 * Creates new wallets (which draw random entropy) and prints their entropy and mnemonic.
 */
object RandomFailureChild {
    const val MNEMONIC_PREFIX = "MNEMONIC: "
    const val ENTROPY_PREFIX = "ENTROPY: "
    const val THREW_PREFIX = "THREW: "
    const val WALLET_COUNT = 2

    @JvmStatic
    fun main(args: Array<String>) {
        // Load first: the loader's File.createTempFile uses SecureRandom too.
        LibLoader.loadLibrary()
        when (args.firstOrNull()) {
            "nextBytes" -> Security.insertProviderAt(BrokenSecureRandomProvider(BrokenSecureRandomProvider.Mode.NEXT_BYTES), 1)
            "constructor" -> Security.insertProviderAt(BrokenSecureRandomProvider(BrokenSecureRandomProvider.Mode.CONSTRUCTOR), 1)
        }
        try {
            // 256-bit strength uses all 32 bytes that mnemonic generation draws from random_buffer.
            repeat(WALLET_COUNT) {
                val wallet = HDWallet(256, "")
                println(ENTROPY_PREFIX + wallet.entropy.joinToString("") { "%02x".format(it) })
                println(MNEMONIC_PREFIX + wallet.mnemonic)
            }
        } catch (t: Throwable) {
            println(THREW_PREFIX + t)
        }
    }
}
