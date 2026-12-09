package com.trustwallet.core.test

import java.io.File
import java.util.concurrent.TimeUnit
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotEquals
import kotlin.test.assertTrue

/**
 * `jni/cpp/Random.cpp` must never hand out non-random bytes: if the platform `SecureRandom` fails,
 * the process has to terminate, like the other random backends do.
 */
class RandomFailureTests {

    private val zeroEntropyMnemonic =
        "abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about"

    // 128 + SIGABRT, what `std::terminate()` / `abort()` leaves as the exit code.
    private val abortExitCode = 134

    private class ChildResult(val exitCode: Int, val output: String)

    private fun runChild(mode: String, vararg jvmArgs: String): ChildResult {
        val java = File(System.getProperty("java.home"), "bin/java").path
        val command = listOf(java, *jvmArgs, "-cp", System.getProperty("java.class.path"), RandomFailureChild::class.java.name, mode)
        val process = ProcessBuilder(command).redirectErrorStream(true).start()
        val output = process.inputStream.bufferedReader().readText()
        assertTrue(process.waitFor(2, TimeUnit.MINUTES), "child JVM did not exit")
        return ChildResult(process.exitValue(), output)
    }

    private fun assertTerminated(result: ChildResult) {
        assertEquals(abortExitCode, result.exitCode, "child should terminate, output:\n${result.output}")
        assertFalse(result.output.contains(RandomFailureChild.MNEMONIC_PREFIX), "no wallet may be created:\n${result.output}")
        assertFalse(result.output.contains(zeroEntropyMnemonic), "all-zero entropy must never be used:\n${result.output}")
    }

    @Test
    fun testWorkingSecureRandomCreatesRandomWallet() {
        val result = runChild("normal")
        assertEquals(0, result.exitCode, result.output)
        val mnemonic = result.output.lineSequence()
            .first { it.startsWith(RandomFailureChild.MNEMONIC_PREFIX) }
            .removePrefix(RandomFailureChild.MNEMONIC_PREFIX)
        assertEquals(12, mnemonic.split(" ").size, mnemonic)
        assertNotEquals(zeroEntropyMnemonic, mnemonic)
    }

    @Test
    fun testFailingNextBytesTerminates() {
        assertTerminated(runChild("nextBytes"))
    }

    @Test
    fun testFailingConstructorTerminates() {
        assertTerminated(runChild("constructor"))
    }

    @Test
    fun testRandomBufferChecksJniExceptions() {
        val result = runChild("normal", "-Xcheck:jni")
        assertEquals(0, result.exitCode, result.output)
        assertFalse(result.output.contains("JNI call made without checking exceptions"), result.output)
    }
}
