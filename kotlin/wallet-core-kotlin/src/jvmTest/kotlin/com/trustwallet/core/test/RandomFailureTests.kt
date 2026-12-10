package com.trustwallet.core.test

import java.io.File
import java.util.concurrent.TimeUnit
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotEquals
import kotlin.test.fail

/**
 * `jni/cpp/Random.cpp` must never hand out non-random bytes: if the platform `SecureRandom` fails,
 * the process has to terminate, like the other random backends do.
 */
class RandomFailureTests {

    // Mnemonics of all-zero entropy, 128 and 256 bits.
    private val zeroEntropyMnemonics = listOf(
        "abandon ".repeat(11) + "about",
        "abandon ".repeat(23) + "art",
    )

    // 128 + SIGABRT, what `std::terminate()` / `abort()` leaves as the exit code.
    private val abortExitCode = 134

    private class ChildResult(val exitCode: Int, val output: String)

    private companion object {
        const val CHILD_TIMEOUT_MINUTES = 2L
    }

    private fun runChild(mode: String, vararg jvmArgs: String): ChildResult {
        val java = File(System.getProperty("java.home"), "bin/java").path
        // Output goes to a file so that waiting is bounded: reading the pipe would block for as long as a hung child lives.
        val outputFile = File.createTempFile("random-failure-child", ".log")
        // The child is expected to die: keep any JVM crash report out of the working directory and skip core dumps.
        val crashReportFile = File(outputFile.path + ".hs_err")
        val command = listOf(
            java,
            "-XX:ErrorFile=${crashReportFile.path}",
            "-XX:-CreateCoredumpOnCrash",
            *jvmArgs,
            "-cp", System.getProperty("java.class.path"),
            RandomFailureChild::class.java.name,
            mode,
        )
        try {
            val process = ProcessBuilder(command).redirectErrorStream(true).redirectOutput(outputFile).start()
            if (!process.waitFor(CHILD_TIMEOUT_MINUTES, TimeUnit.MINUTES)) {
                process.destroyForcibly().waitFor()
                fail("child JVM did not exit, output:\n${outputFile.readText()}")
            }
            return ChildResult(process.exitValue(), outputFile.readText())
        } finally {
            outputFile.delete()
            crashReportFile.delete()
        }
    }

    private fun assertTerminated(result: ChildResult) {
        assertEquals(abortExitCode, result.exitCode, "child should terminate, output:\n${result.output}")
        assertFalse(result.output.contains(RandomFailureChild.MNEMONIC_PREFIX), "no wallet may be created:\n${result.output}")
        zeroEntropyMnemonics.forEach {
            assertFalse(result.output.contains(it), "all-zero entropy must never be used:\n${result.output}")
        }
    }

    private fun linesWithPrefix(output: String, prefix: String) =
        output.lineSequence().filter { it.startsWith(prefix) }.map { it.removePrefix(prefix) }.toList()

    @Test
    fun testWorkingSecureRandomCreatesRandomWallet() {
        val result = runChild("normal")
        assertEquals(0, result.exitCode, result.output)

        val entropies = linesWithPrefix(result.output, RandomFailureChild.ENTROPY_PREFIX)
        val mnemonics = linesWithPrefix(result.output, RandomFailureChild.MNEMONIC_PREFIX)
        assertEquals(RandomFailureChild.WALLET_COUNT, entropies.size, result.output)
        assertEquals(RandomFailureChild.WALLET_COUNT, mnemonics.size, result.output)

        entropies.forEach { entropy ->
            assertEquals(64, entropy.length, entropy) // 32 bytes, hex
            // A half left at zero means random_buffer did not fill the whole buffer.
            assertNotEquals("0".repeat(32), entropy.take(32), "first half not filled: $entropy")
            assertNotEquals("0".repeat(32), entropy.drop(32), "second half not filled: $entropy")
        }
        assertNotEquals(entropies[0], entropies[1], "random_buffer returned the same bytes twice")

        mnemonics.forEach { mnemonic ->
            assertEquals(24, mnemonic.split(" ").size, mnemonic)
            assertFalse(mnemonic in zeroEntropyMnemonics, mnemonic)
        }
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
