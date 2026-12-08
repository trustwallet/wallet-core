package com.trustwallet.core.app.utils

import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Test
import wallet.core.jni.StoredKey
import wallet.core.jni.CoinType
import wallet.core.jni.StoredKeyEncryption
import java.io.File
import java.util.UUID

class TestKeyStore {

    init {
        System.loadLibrary("TrustWalletCore")
    }

    @Test
    fun testDecryptMnemonic() {
        val keyStore = StoredKey("Test Wallet", "password".toByteArray())
        val result = keyStore.decryptMnemonic("wrong".toByteArray())
        val result2 = keyStore.decryptMnemonic("password".toByteArray())

        assertNull(result)
        assertNotNull(result2)
    }

    @Test
    fun testDecryptMnemonicAes192Ctr() {
        val keyStore = StoredKey("Test Wallet", "password".toByteArray(), StoredKeyEncryption.AES192CTR)
        val result = keyStore.decryptMnemonic("wrong".toByteArray())
        val result2 = keyStore.decryptMnemonic("password".toByteArray())

        assertNull(result)
        assertNotNull(result2)
    }

    @Test
    fun testDecryptMnemonicAes256Ctr() {
        val keyStore = StoredKey("Test Wallet", "password".toByteArray(), StoredKeyEncryption.AES256CTR)
        val result = keyStore.decryptMnemonic("wrong".toByteArray())
        val result2 = keyStore.decryptMnemonic("password".toByteArray())

        assertNull(result)
        assertNotNull(result2)
    }

    @Test
    fun testRemoveCoins() {
        val password = "password".toByteArray()
        val keyStore = StoredKey("Test Wallet", password)
        val wallet = keyStore.wallet(password)

        assertNotNull(keyStore.accountForCoin(CoinType.BITCOIN, wallet))
        assertNotNull(keyStore.accountForCoin(CoinType.ETHEREUM, wallet))
        assertEquals(keyStore.accountCount(), 2)

        keyStore.removeAccountForCoin(CoinType.BITCOIN)

        assertEquals(keyStore.accountCount(), 1)
        assertEquals(keyStore.account(0).coin(), CoinType.ETHEREUM)
    }

    @Test
    fun testLongHexPassword() {
        val json = """
            {
            "address": "34bae2218c254ed190c0f5b1dd4323aee8e7da09",
            "id": "86066d8c-8dba-4d81-afd4-934e2a2b72a2",
            "version": 3,
            "crypto": {
                "cipher": "aes-128-ctr",
                "cipherparams": {
                    "iv": "a4976ad73057007ad788d1f792db851d"
                },
                "ciphertext": "5e4458d69964172c492616b751d6589b4ad7da4217dcfccecc3f4e515a934bb8",
                "kdf": "scrypt",
                "kdfparams": {
                    "dklen": 32,
                    "n": 4096,
                    "p": 6,
                    "r": 8,
                    "salt": "24c72d92bf88a4f7c7b3f5e3cb3620714d71fceabbb0bc6099f50c6d5d898e7c"
                },
                "mac": "c15e3035ddcaca766dfc56648978d33e94d3c57d4a5e13fcf8b5f8dbb0902900"
            }
        }
        """.trimIndent()
        val password = "2d6eefbfbd4622efbfbdefbfbd516718efbfbdefbfbdefbfbdefbfbd59efbfbd30efbfbdefbfbd3a4348efbfbd2aefbfbdefbfbd49efbfbd27efbfbd0638efbfbdefbfbdefbfbd4cefbfbd6befbfbdefbfbd6defbfbdefbfbd63efbfbd5aefbfbd61262b70efbfbdefbfbdefbfbdefbfbdefbfbdc7aa373163417cefbfbdefbfbdefbfbd44efbfbdefbfbd1d10efbfbdefbfbdefbfbd61dc9e5b124befbfbd11efbfbdefbfbd2fefbfbdefbfbd3d7c574868efbfbdefbfbdefbfbd37043b7b5c1a436471592f02efbfbd18efbfbdefbfbd2befbfbdefbfbd7218efbfbd6a68efbfbdcb8e5f3328773ec48174efbfbd67efbfbdefbfbdefbfbdefbfbdefbfbd2a31efbfbd7f60efbfbdd884efbfbd57efbfbd25efbfbd590459efbfbd37efbfbd2bdca20fefbfbdefbfbdefbfbdefbfbd39450113efbfbdefbfbdefbfbd454671efbfbdefbfbdd49fefbfbd47efbfbdefbfbdefbfbdefbfbd00efbfbdefbfbdefbfbdefbfbd05203f4c17712defbfbd7bd1bbdc967902efbfbdc98a77efbfbd707a36efbfbd12efbfbdefbfbd57c78cefbfbdefbfbdefbfbd10efbfbdefbfbdefbfbde1a1bb08efbfbdefbfbd26efbfbdefbfbd58efbfbdefbfbdc4b1efbfbd295fefbfbd0eefbfbdefbfbdefbfbd0e6eefbfbd"
        val pass = password.toHexByteArray()
        val keyStore = StoredKey.importJSON(json.toByteArray())
        val privateKey = keyStore.decryptPrivateKey(pass)
        assertEquals(privateKey.toHex(), "0x043c5429c7872502531708ec0d821c711691402caf37ef7ba78a8c506f10653b")
    }

    @Test
    fun testExportJSON() {
        val password = "password".toByteArray()
        val keyStore = StoredKey("Test Wallet", password)
        val json = keyStore.exportJSON()
        assertNotNull(json)

        val newKeyStore = StoredKey.importJSON(json)
        val privateKey = newKeyStore.decryptPrivateKey("".toByteArray())
        assertNull(privateKey)
    }

    @Test
    fun testImportKeyEncodedEthereum() {
        val privateKeyHex = "9cdb5cab19aec3bd0fcd614c5f185e7a1d97634d4225730eba22497dc89a716c"
        val password = "password".toByteArray()
        val key = StoredKey.importPrivateKeyEncoded(privateKeyHex, "name", password, CoinType.ETHEREUM)
        val json = key.exportJSON()

        val keyStore = StoredKey.importJSON(json)
        val storedEncoded = keyStore.decryptPrivateKeyEncoded(password)

        assertTrue(keyStore.hasPrivateKeyEncoded())
        assertNotNull(keyStore)
        assertNotNull(storedEncoded)
        assertEquals(privateKeyHex, storedEncoded)
    }

    @Test
    fun testStoreWithTemporaryFile() {
        val password = "password".toByteArray()
        val keyStore = StoredKey("Test Wallet", password)

        // Use UUID-generated names in the system temp directory — no file is
        // created upfront, avoiding the TOCTOU race of create-then-delete.
        // Both paths share the same directory so rename(2) is atomic.
        val tmpDir = File(System.getProperty("java.io.tmpdir")!!)
        val destFile = File(tmpDir, UUID.randomUUID().toString() + ".json")
        val tempFile = File(tmpDir, UUID.randomUUID().toString() + ".json.tmp")

        try {
            assertTrue(keyStore.storeWithTemporaryFile(destFile.absolutePath, tempFile.absolutePath))
            assertTrue(destFile.exists())
            assertFalse(tempFile.exists()) // rename consumed the temp file

            val loaded = StoredKey.load(destFile.absolutePath)
            assertNotNull(loaded)
        } finally {
            destFile.delete()
            tempFile.delete()
        }
    }

    fun testFixScryptWithEmptySalt() {
        val gMnemonic = "team engine square letter hero song dizzy scrub tornado fabric divert saddle"
        val password = "password".toByteArray()
        val walletID = "8e334366-020b-493f-81ab-a946432f536d"

        val json = """
            {
              "activeAccounts": [
                {
                  "address": "bc1qturc268v0f2srjh4r2zu4t6zk4gdutqd5a6zny",
                  "coin": 0,
                  "derivationPath": "m/84'/0'/0'/0/0",
                  "extendedPublicKey": "zpub6qbsWdbcKW9sC6shTKK4VEhfWvDCoWpfLnnVfYKHLHt31wKYUwH3aFDz4WLjZvjHZ5W4qVEyk37cRwzTbfrrT1Gnu8SgXawASnkdQ994atn",
                  "publicKey": "02df6fc590ab3101bbe0bb5765cbaeab9b5dcfe09ac9315d707047cbd13bc7e006"
                }
              ],
              "crypto": {
                "cipher": "aes-128-ctr",
                "cipherparams": { "iv": "f375d3903fa00839c43109b1d26436b7" },
                "ciphertext": "9768cdec22c3b0d5d7eced4e5387c138045367b9481d5cf017d262e645accd478f0f197f6dcb97e2ce9105fee0e7074d891a9826df3bc8f4dca17f5cdfb9992b86e40f26028c5a392cb2de17",
                "kdf": "scrypt",
                "kdfparams": { "dklen": 32, "n": 16384, "p": 4, "r": 8, "salt": "" },
                "mac": "bbdba986c713d91828a7a2f031d3535414967fce81c6c826b50b0cfab8783dfc"
              },
              "id": "8e334366-020b-493f-81ab-a946432f536d",
              "name": "name",
              "type": "mnemonic",
              "version": 3
            }
        """.trimIndent()

        val key = StoredKey.importJSON(json.toByteArray())
        assertEquals(walletID, key.identifier())

        val cryptoBefore = JSONObject(String(key.exportJSON())).getJSONObject("crypto")
        val saltBefore = cryptoBefore.getJSONObject("kdfparams").getString("salt")
        val ciphertextBefore = cryptoBefore.getString("ciphertext")
        assertEquals("", saltBefore)

        assertTrue(key.fixEncryption(password))

        val tmpFile = File.createTempFile("scrypt-empty-salt", ".json")
        try {
            assertTrue(key.store(tmpFile.absolutePath))

            val reloadedKey = StoredKey.load(tmpFile.absolutePath)
            assertNotNull(reloadedKey)

            assertEquals(walletID, reloadedKey.identifier())

            val cryptoAfter = JSONObject(String(reloadedKey.exportJSON())).getJSONObject("crypto")
            val saltAfter = cryptoAfter.getJSONObject("kdfparams").getString("salt")
            val ciphertextAfter = cryptoAfter.getString("ciphertext")

            assertTrue(saltAfter.isNotEmpty())
            assertNotEquals(ciphertextBefore, ciphertextAfter)

            assertEquals(gMnemonic, reloadedKey.decryptMnemonic(password))
        } finally {
            tmpFile.delete()
        }
    }

    @Test
    fun testImportKeyEncodedSolana() {
        val privateKeyBase58 = "A7psj2GW7ZMdY4E5hJq14KMeYg7HFjULSsWSrTXZLvYr"
        val password = "password".toByteArray()
        val key = StoredKey.importPrivateKeyEncoded(privateKeyBase58, "name", password, CoinType.SOLANA)
        val json = key.exportJSON()

        val keyStore = StoredKey.importJSON(json)
        val storedEncoded = keyStore.decryptPrivateKeyEncoded(password)

        assertTrue(keyStore.hasPrivateKeyEncoded())
        assertNotNull(keyStore)
        assertNotNull(storedEncoded)
        assertEquals(privateKeyBase58, storedEncoded)
    }

    // Keystore generated by wallet-core 4.10.1, which silently skipped non-hardened steps on Ed25519 curves.
    // The private keys below are the keys those accounts really used.
    @Test
    fun testFixDerivationPaths() {
        val json = """
            {
              "activeAccounts": [
                {
                  "address": "0.0.302a300506032b657003210026905e4e2f45c749ab8fa8170c7e5ba61a34a04f64f2118dc57d4c0e981e31b9",
                  "coin": 3030,
                  "derivationPath": "m/44'/3030'/0'/0'/0",
                  "publicKey": "26905e4e2f45c749ab8fa8170c7e5ba61a34a04f64f2118dc57d4c0e981e31b9"
                },
                {
                  "address": "FXdpnPLpQYRU8JTA4ru72Tyct5toxjBGCWFKWrbvi3HG",
                  "coin": 291,
                  "derivationPath": "m/44'/899'/0'/0/0",
                  "extendedPublicKey": "xpub6CYybkDbErj1YBcbRnzT3aKsaBKSkAZZd7DkX6uyg3eHn76H6kh8BP1rFmkmDPiwoHjixd3NpUfSc4US9Ae4izvPUJE3PRu6odPNZEMjiYN",
                  "publicKey": "d7dcad97047069409604862e9b7dbc436a2f8794dd6b12afb4b767fdfd203eaf"
                },
                {
                  "address": "0:4aac5a84218785438b192df26109c1778711a8b55c7c6499546a72087b6ab23f",
                  "coin": 396,
                  "derivationPath": "m/44'/396'/0'/0/0",
                  "publicKey": "ff5ee8bd3a7932d213355a7b94540ee171cbb2ef323c636d50ee9b3f2e6ec312"
                },
                {
                  "address": "HiipoCKL8hX2RVmJTz3vaLy34hS2zLhWWMkUWtw85TmZ",
                  "coin": 501,
                  "derivationPath": "m/44'/501'/0'",
                  "publicKey": "f86b18399096c8134dd185f1e72dd7e26528772a2a998abfd81c5f8c547223d0"
                },
                {
                  "address": "addr1q8k60h846ye8n0wypupxx0p489d6mhpnw3w7uu9u3873s8284s5wncxm4xqsyp3swf3dpfw79gud45wgxgtv0lwjvcsqwn4pel",
                  "coin": 1815,
                  "derivationPath": "m/1852'/1815'/0'/0/0",
                  "publicKey": "193c32026f05eeef934c9279af8925cc21fa4dfe4996d891888e5785484dc62ba5fbf512b9b10fbe8619b08c5cbc7bacd25ae20d7372a47f2c95582d08d759a74e9221d22ea19b511807ea8212ddb8c91a51c11c1dfc1ea3a83403fc1d8fb6da54e47328b3ac427062fddd4f1f914d67eb4f72b1f1ede60391671806b046bfbd"
                },
                {
                  "address": "0x494f60cb6Ac2c8F5E1393aD9FdBdF4Ad589507F7",
                  "coin": 60,
                  "derivationPath": "m/44'/60'/0'/0/0",
                  "publicKey": "04cc32a479080d83fdcf69966713f0aad1bc1dc3ecf873b034894e84259841bc1c9b122717803e68905220ff54952d3f5ea2ab2698ca31f843addf94ae73fae9fd"
                },
                {
                  "address": "d7f4ef60898bbebeb45d7a7d63ba111e85da7c9aef0adb34c0dad72a2af27fa1",
                  "coin": 397,
                  "derivationPath": "m/44'/397'/0'/0/1"
                },
                {
                  "address": "GBQBWAATUREYVUQ6ZJDXMNGFSS32TYFNLNSM4W7LFCGCTPWLMQGTARHQ",
                  "coin": 148,
                  "derivationPath": "m/44'/148'/0/1'"
                }
              ],
              "crypto": {
                "cipher": "aes-128-ctr",
                "cipherparams": {
                  "iv": "c63b7694215333a9b4ae362f65446abf"
                },
                "ciphertext": "ff18dcd0167a90f54a2f56b9e082d58bc42548d99757c4667d73da2e389a5d64e3a2a32a1906bf5e61bf87573d0b7f8521c29b35d47781d658ffe876ca7969ed7166c542a0bc5d7d6e08d5f8",
                "kdf": "scrypt",
                "kdfparams": {
                  "dklen": 32,
                  "n": 16384,
                  "p": 4,
                  "r": 8,
                  "salt": "0993ad8059bcc927bc16b15f0c3995a402af83229cd8c6d05b1ba4e12e0d39e1"
                },
                "mac": "b929f5e7bf5721c2751f87e83e95c1966e9670aedf589e810014dc725caabee0"
              },
              "id": "d7f59c11-07f6-4708-aaff-58d270f770ea",
              "name": "legacy-ed25519",
              "type": "mnemonic",
              "version": 3
            }
        """.trimIndent()
        val password = "password".toByteArray()
        val expected = listOf(
            Triple(CoinType.HEDERA, "m/44'/3030'/0'/0'", "0xe84aad33a8b37882ad967cbbfd8f014c1507c30552d39a8d3cae549065d827c9"),
            Triple(CoinType.IOST, "m/44'/899'/0'", "0x1e66d6c1999dc94cee1497b5ec7b6672f60cce3317bd1f85285292b7c68c5fa6"),
            Triple(CoinType.EVERSCALE, "m/44'/396'/0'", "0x50332f1dedc043744ddf2caaeb08fd6d9c135b76b62dfc294987561e08c88f8b"),
            Triple(CoinType.SOLANA, "m/44'/501'/0'", "0xd81b5c525979e487736b69cb84ed8331559de17294f38491b304555c26687e83"),
            Triple(CoinType.CARDANO, "m/1852'/1815'/0'/0/0", "0x089e59fe8eab91ac53551d7a0330d7751c0548362c9b97dde2e1165cef6d6c4dce82e4118d2482e991b0eada5865d0678e34705ccbc19c57034db3ce8ecb3f7fa5fbf512b9b10fbe8619b08c5cbc7bacd25ae20d7372a47f2c95582d08d759a77066a7c527576b2a317affe79333e1d5fc9c8d2f1afb733acd368fcef26d6c4d958d4af348be4f2d455d4377577ca1787790db3342ea346e2e0c8e14cfa65d9654e47328b3ac427062fddd4f1f914d67eb4f72b1f1ede60391671806b046bfbd"),
            Triple(CoinType.ETHEREUM, "m/44'/60'/0'/0/0", "0x7c31f39a3be635a842da243e5c5e4da6885b04d302288b812449c07604f7f8f7"),
            Triple(CoinType.NEAR, "m/44'/397'/0'", "0x8c3854c86407a6ee5e48e9c6ead96a6377784fb3b6f868f3e6dd615660926cd4"),
            Triple(CoinType.STELLAR, "m/44'/148'/1'", "0x25d67329c2c86348f9e7240be165e9f3c49808ab51c110c530e7dd7c6b6380c8"),
        )
        val keyStore = StoredKey.importJSON(json.toByteArray())

        // The legacy Hedera path `m/44'/3030'/0'/0'/0` cannot be derived before the fix.
        assertNull(keyStore.privateKey(CoinType.HEDERA, password))

        assertTrue(keyStore.fixDerivationPaths())
        assertFalse(keyStore.fixDerivationPaths())

        val wallet = keyStore.wallet(password)
        assertEquals(expected.size, keyStore.accountCount())
        expected.forEachIndexed { index, (coin, path, privateKeyHex) ->
            val account = keyStore.account(index)
            assertEquals(coin, account.coin())
            assertEquals(path, account.derivationPath())
            val privateKey = wallet.getKey(coin, account.derivationPath())
            assertEquals(privateKeyHex, privateKey.data().toHex())
            assertEquals(account.address(), coin.deriveAddress(privateKey))
        }
        assertEquals(expected[0].third, keyStore.privateKey(CoinType.HEDERA, password).data().toHex())
    }
}
