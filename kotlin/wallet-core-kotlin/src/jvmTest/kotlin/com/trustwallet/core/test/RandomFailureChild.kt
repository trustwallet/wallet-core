package com.trustwallet.core.test

import com.trustwallet.core.HDWallet
import com.trustwallet.core.LibLoader
import java.security.Security

/**
 * Runs in a separate JVM started by [RandomFailureTests], because a correct fix terminates the process.
 * Creates a new wallet (which draws random entropy) and prints the outcome.
 */
object RandomFailureChild {
    const val MNEMONIC_PREFIX = "MNEMONIC: "
    const val THREW_PREFIX = "THREW: "

    @JvmStatic
    fun main(args: Array<String>) {
        // Load first: the loader's File.createTempFile uses SecureRandom too.
        LibLoader.loadLibrary()
        when (args.firstOrNull()) {
            "nextBytes" -> Security.insertProviderAt(BrokenSecureRandomProvider(BrokenSecureRandomProvider.Mode.NEXT_BYTES), 1)
            "constructor" -> Security.insertProviderAt(BrokenSecureRandomProvider(BrokenSecureRandomProvider.Mode.CONSTRUCTOR), 1)
        }
        try {
            println(MNEMONIC_PREFIX + HDWallet(128, "").mnemonic)
        } catch (t: Throwable) {
            println(THREW_PREFIX + t)
        }
    }
}
