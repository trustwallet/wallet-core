package com.trustwallet.core.test

import java.security.Provider
import java.security.SecureRandomSpi

/**
 * Test-only security provider whose `SecureRandom` fails, to simulate a broken platform random source.
 * Registered first, it is what `new SecureRandom()` in `jni/cpp/Random.cpp` picks up.
 */
class BrokenSecureRandomProvider(mode: Mode) :
    Provider("BrokenSecureRandom", "1.0", "Test-only failing SecureRandom") {

    enum class Mode { NEXT_BYTES, CONSTRUCTOR }

    init {
        val spi = when (mode) {
            Mode.NEXT_BYTES -> FailingNextBytesSpi::class
            Mode.CONSTRUCTOR -> FailingConstructorSpi::class
        }
        put("SecureRandom.Broken", spi.java.name)
    }

    class FailingNextBytesSpi : SecureRandomSpi() {
        override fun engineSetSeed(seed: ByteArray) = Unit
        override fun engineNextBytes(bytes: ByteArray): Unit =
            throw IllegalStateException("simulated SecureRandom.nextBytes failure")
        override fun engineGenerateSeed(numBytes: Int) = ByteArray(numBytes)
    }

    class FailingConstructorSpi : SecureRandomSpi() {
        init {
            throw IllegalStateException("simulated SecureRandom constructor failure")
        }

        override fun engineSetSeed(seed: ByteArray) = Unit
        override fun engineNextBytes(bytes: ByteArray) = Unit
        override fun engineGenerateSeed(numBytes: Int) = ByteArray(numBytes)
    }
}
