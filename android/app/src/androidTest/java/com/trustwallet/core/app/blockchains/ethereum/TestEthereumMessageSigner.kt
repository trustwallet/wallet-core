package com.trustwallet.core.app.blockchains.ethereum

import com.trustwallet.core.app.utils.Numeric
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test
import wallet.core.jni.CoinType
import wallet.core.jni.EthereumMessageSigner
import wallet.core.jni.PrivateKey

class TestEthereumMessageSigner {

    init {
        System.loadLibrary("TrustWalletCore")
    }

    @Test
    fun testEthereumSignAndVerifyMessageLegacy() {
        val data = Numeric.hexStringToByteArray("03a9ca895dca1623c7dfd69693f7b4111f5d819d2e145536e0b03c136025a25d")
        val privateKey = PrivateKey(data)
        val publicKey = privateKey.getPublicKey(CoinType.ETHEREUM)
        val msg = "Foo"
        val signature = EthereumMessageSigner.signMessage(privateKey, msg)
        assertEquals(signature, "21a779d499957e7fd39392d49a079679009e60e492d9654a148829be43d2490736ec72bc4a5644047d979c3cf4ebe2c1c514044cf436b063cb89fc6676be71101b");
        assertTrue(EthereumMessageSigner.verifyMessage(publicKey, msg, signature))
    }

    @Test
    fun testEthereumSignAndVerifyMessageLegacyHex() {
        val data = Numeric.hexStringToByteArray("9066aa168c379a403becb235c15e7129c133c244e56a757ab07bc369288bcab0")
        val privateKey = PrivateKey(data)
        val publicKey = privateKey.getPublicKey(CoinType.ETHEREUM)
        val msg = "0xc0a96273d5c3fbe4d4000491f08daef9c17f88df846c1d6f57eb5f33c1fbd035"
        val signature = EthereumMessageSigner.signMessage(privateKey, msg)
        assertEquals(signature, "b18a666ad08bf9bfcd39920b26b5a5d1486b67b45119810b3c7bda22e41e5c4c1bfbe0c932f6c14df4947a18ba310831a37b7307d724a3ac2a4935b99d7075141b");
        assertTrue(EthereumMessageSigner.verifyMessage(publicKey, msg, signature))
    }

    @Test
    fun testEthereumSignAndVerifyMessage712Legacy() {
        val data = Numeric.hexStringToByteArray("03a9ca895dca1623c7dfd69693f7b4111f5d819d2e145536e0b03c136025a25d")
        val privateKey = PrivateKey(data)
        val publicKey = privateKey.getPublicKey(CoinType.ETHEREUM)
        val msg = """
            {
                "types": {
                    "EIP712Domain": [
                        {"name": "name", "type": "string"},
                        {"name": "version", "type": "string"},
                        {"name": "chainId", "type": "uint256"},
                        {"name": "verifyingContract", "type": "address"}
                    ],
                    "Person": [
                        {"name": "name", "type": "string"},
                        {"name": "wallet", "type": "address"}
                    ]
                },
                "primaryType": "Person",
                "domain": {
                    "name": "Ether Person",
                    "version": "1",
                    "chainId": 0,
                    "verifyingContract": "0xCcCCccccCCCCcCCCCCCcCcCccCcCCCcCcccccccC"
                },
                "message": {
                    "name": "Cow",
                    "wallet": "CD2a3d9F938E13CD947Ec05AbC7FE734Df8DD826"
                }
            }
        """.trimIndent()
        val signature = EthereumMessageSigner.signTypedMessage(privateKey, msg)
        assertEquals(signature, "446434e4c34d6b7456e5f07a1b994b88bf85c057234c68d1e10c936b1c85706c4e19147c0ac3a983bc2d56ebfd7146f8b62bcea6114900fe8e7d7351f44bf3761c");
        assertTrue(EthereumMessageSigner.verifyMessage(publicKey, msg, signature))
    }

    @Test
    fun testEthereumSignAndVerifyMessage712Eip155() {
        val data = Numeric.hexStringToByteArray("03a9ca895dca1623c7dfd69693f7b4111f5d819d2e145536e0b03c136025a25d")
        val privateKey = PrivateKey(data)
        val publicKey = privateKey.getPublicKey(CoinType.ETHEREUM)
        val msg = """
            {
                "types": {
                    "EIP712Domain": [
                        {"name": "name", "type": "string"},
                        {"name": "version", "type": "string"},
                        {"name": "chainId", "type": "uint256"},
                        {"name": "verifyingContract", "type": "address"}
                    ],
                    "Person": [
                        {"name": "name", "type": "string"},
                        {"name": "wallet", "type": "address"}
                    ]
                },
                "primaryType": "Person",
                "domain": {
                    "name": "Ether Person",
                    "version": "1",
                    "chainId": 0,
                    "verifyingContract": "0xCcCCccccCCCCcCCCCCCcCcCccCcCCCcCcccccccC"
                },
                "message": {
                    "name": "Cow",
                    "wallet": "CD2a3d9F938E13CD947Ec05AbC7FE734Df8DD826"
                }
            }
        """.trimIndent()
        val signature = EthereumMessageSigner.signTypedMessageEip155(privateKey, msg, 0)
        assertEquals(signature, "446434e4c34d6b7456e5f07a1b994b88bf85c057234c68d1e10c936b1c85706c4e19147c0ac3a983bc2d56ebfd7146f8b62bcea6114900fe8e7d7351f44bf37624");
        assertTrue(EthereumMessageSigner.verifyMessage(publicKey, msg, signature))
    }

    @Test
    fun testEthereumSignAndVerifyMessageEip155() {
        val data = Numeric.hexStringToByteArray("03a9ca895dca1623c7dfd69693f7b4111f5d819d2e145536e0b03c136025a25d")
        val privateKey = PrivateKey(data)
        val publicKey = privateKey.getPublicKey(CoinType.ETHEREUM)
        val msg = "Foo"
        val signature = EthereumMessageSigner.signMessageEip155(privateKey, msg, 0)
        assertEquals(signature, "21a779d499957e7fd39392d49a079679009e60e492d9654a148829be43d2490736ec72bc4a5644047d979c3cf4ebe2c1c514044cf436b063cb89fc6676be711023");
        assertTrue(EthereumMessageSigner.verifyMessage(publicKey, msg, signature))
    }
}
