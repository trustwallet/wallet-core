// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

import WalletCore
import XCTest

// Signing with a `PrivateKey` handle, so the key bytes never have to reach Swift, through the Swift
// bindings. Each case compares the result byte for byte with the app's current flow: copy the key
// bytes into the input (or pass them as hex), then sign with the public API.
class SignWithPrivateKeyTests: XCTestCase {
    let mnemonic = "team engine square letter hero song dizzy scrub tornado fabric divert saddle"

    // The default key of `coin`, as a handle that stays inside WalletCore.
    func makeKey(_ coin: CoinType) -> PrivateKey {
        HDWallet(mnemonic: mnemonic, passphrase: "")!.getKeyForCoin(coin: coin)!
    }

    // MARK: - Transactions

    func ethereumTransferInput() -> EthereumSigningInput {
        EthereumSigningInput.with {
            $0.chainID = Data(hexString: "01")!
            $0.nonce = Data(hexString: "00")!
            $0.gasPrice = Data(hexString: "04a817c800")!
            $0.gasLimit = Data(hexString: "5208")!
            $0.toAddress = "0x3535353535353535353535353535353535353535"
            $0.transaction = EthereumTransaction.with {
                $0.transfer = EthereumTransaction.Transfer.with {
                    $0.amount = Data(hexString: "0de0b6b3a7640000")!
                }
            }
        }
    }

    func testEthereumTransactionMatchesAnySigner() throws {
        let key = makeKey(.ethereum)
        let input = ethereumTransferInput()

        let signed = try XCTUnwrap(AnySigner.nativeSignWithPrivateKey(data: try input.serializedData(), coin: .ethereum, key: key))

        var baselineInput = input
        baselineInput.privateKey = key.data
        let baseline: EthereumSigningOutput = AnySigner.sign(input: baselineInput, coin: .ethereum)
        XCTAssertEqual(signed.hexString, try baseline.serializedData().hexString)
        XCTAssertEqual(try EthereumSigningOutput(serializedData: signed).error, .ok)
    }

    func testTronTransactionMatchesAnySigner() throws {
        let key = makeKey(.tron)
        let input = TronSigningInput.with {
            $0.transaction = TronTransaction.with {
                $0.contractOneof = .transfer(TronTransferContract.with {
                    $0.ownerAddress = CoinType.tron.deriveAddress(privateKey: key)
                    $0.toAddress = "THTR75o8xXAgCTQqpiot2AFRAjvW1tSbVV"
                    $0.amount = 2000000
                })
                $0.timestamp = 1539295479000
                $0.expiration = 1539295479000 + 10 * 60 * 60 * 1000
                $0.blockHeader = TronBlockHeader.with {
                    $0.timestamp = 1539295479000
                    $0.number = 3111739
                    $0.version = 3
                    $0.txTrieRoot = Data(hexString: "64288c2db0641316762a99dbb02ef7c90f968b60f9f2e410835980614332f86d")!
                    $0.parentHash = Data(hexString: "00000000002f7b3af4f5f8b9e23a30c530f719f165b742e7358536b280eead2d")!
                    $0.witnessAddress = Data(hexString: "415863f6091b8e71766da808b1dd3159790f61de7d")!
                }
            }
        }

        let signed = try XCTUnwrap(AnySigner.nativeSignWithPrivateKey(data: try input.serializedData(), coin: .tron, key: key))

        var baselineInput = input
        baselineInput.privateKey = key.data
        let baseline: TronSigningOutput = AnySigner.sign(input: baselineInput, coin: .tron)
        XCTAssertEqual(signed.hexString, try baseline.serializedData().hexString)
        XCTAssertEqual(try TronSigningOutput(serializedData: signed).error, .ok)
    }

    func solanaTransferInput() -> SolanaSigningInput {
        SolanaSigningInput.with {
            $0.recentBlockhash = "8oFmGuWUpsy8h8WP8AXTp3yhcLt4gQJRG5GxNcK7jfhX"
            $0.transferTransaction = SolanaTransfer.with {
                $0.recipient = "EN2sCsJ1WDV8UFqsiTXHcUPUxQ4juE71eCknHYYMifkd"
                $0.value = 42000
            }
        }
    }

    func testSolanaTransactionMatchesAnySigner() throws {
        let key = makeKey(.solana)
        let input = solanaTransferInput()

        let signed = try XCTUnwrap(AnySigner.nativeSignWithPrivateKey(data: try input.serializedData(), coin: .solana, key: key))

        var baselineInput = input
        baselineInput.privateKey = key.data
        let baseline: SolanaSigningOutput = AnySigner.sign(input: baselineInput, coin: .solana)
        XCTAssertEqual(signed.hexString, try baseline.serializedData().hexString)
        XCTAssertEqual(try SolanaSigningOutput(serializedData: signed).error, .ok)
    }

    func testTransactionRefusals() throws {
        let key = makeKey(.ethereum)
        let input = try ethereumTransferInput().serializedData()

        XCTAssertNil(AnySigner.nativeSignWithPrivateKey(data: input, coin: .cosmos, key: key))
        XCTAssertNil(AnySigner.nativeSignWithPrivateKey(data: Data(hexString: "ffffffff")!, coin: .ethereum, key: key))

        var withKey = ethereumTransferInput()
        withKey.privateKey = Data(repeating: 0x46, count: 32)
        XCTAssertNil(AnySigner.nativeSignWithPrivateKey(data: try withKey.serializedData(), coin: .ethereum, key: key))
    }

    // MARK: - Messages

    func testBizUserOpHashMatchesBiz() throws {
        let key = makeKey(.smartChain)
        let chainId = Data(hexString: "38")! // 56
        let codeAddress = "0x2e234DAe75C793f67A35089C9d99245E1C58470b"
        let typeHash = "0x4f51e7a567f083a31264743067875fc6a7ae45c32c5bd71f6a998c4625b13867"
        let domainSeparatorHash = "0xd87cd6ef79d4e2b95e15ce8abf732db51ec771f1ca2edccf22a46c729ac56472"
        let userOpHash = "0xf177858c1c500e51f38ffe937bed7e4d3a8678725900be4682d3ce04d97071eb"

        let signed = try XCTUnwrap(EthereumMessageSigner.signBizUserOpHash(privateKey: key, chainId: chainId, codeAddress: codeAddress, codeName: "Biz", codeVersion: "v1.0.0",
                                                                           typeHash: typeHash, domainSeparatorHash: domainSeparatorHash, userOpHash: userOpHash))

        // The app's flow: the encoded hash with sender = the account, then the signed hash.
        let sender = CoinType.smartChain.deriveAddress(privateKey: key)
        let encoded = Biz.getEncodedHash(chainId: chainId, codeAddress: codeAddress, codeName: "Biz", codeVersion: "v1.0.0", typeHash: typeHash,
                                         domainSeparatorHash: domainSeparatorHash, sender: sender, userOpHash: userOpHash)!
        let baseline = Biz.getSignedHash(hash: "0x" + encoded.hexString, privateKey: key.data.hexString)!
        XCTAssertEqual(signed.hexString, baseline.hexString)
    }

    func testEip7702AuthorizationMatchesEip7702() throws {
        let key = makeKey(.ethereum)
        let chainId = Data(hexString: "01")!
        let nonce = Data(hexString: "01")!
        let contract = "0xB91aaa96B138A1B1D94c9df4628187132c5F2bf1"

        let signed = try XCTUnwrap(EthereumMessageSigner.signEip7702Authorization(privateKey: key, chainId: chainId, contractAddress: contract, nonce: nonce))
        let baseline = Eip7702.signAuthorization(chainId: chainId, contractAddress: contract, nonce: nonce, privateKey: key.data.hexString)!
        XCTAssertEqual(signed, baseline)

        XCTAssertNil(EthereumMessageSigner.signEip7702Authorization(privateKey: key, chainId: chainId, contractAddress: "0x1234", nonce: nonce))
    }

    func testSolanaMessageMatchesMessageSigner() throws {
        let key = makeKey(.solana)
        let text = "Hello world"

        let signed = try XCTUnwrap(SolanaMessageSigner.signMessage(privateKey: key, message: Data(text.utf8)))
        XCTAssertEqual(signed.count, 64)

        let input = SolanaMessageSigningInput.with {
            $0.privateKey = key.data
            $0.message = text
        }
        let output = try SolanaMessageSigningOutput(serializedData: MessageSigner.sign(coin: .solana, input: try input.serializedData())!)
        XCTAssertEqual(output.error, .ok)
        XCTAssertEqual(signed.hexString, Base58.decodeNoCheck(string: output.signature)!.hexString)
    }

    // A Solana "message" that is exactly a transaction message is refused, so it can never yield a
    // transaction signature. The same bytes with one extra byte are not a transaction and are signed.
    func testSolanaMessageThatIsTransactionRefused() throws {
        let key = makeKey(.solana)
        var input = solanaTransferInput()
        input.privateKey = key.data
        let output: SolanaSigningOutput = AnySigner.sign(input: input, coin: .solana)
        let transactionMessage = Base58.decodeNoCheck(string: output.unsignedTx)!

        XCTAssertNil(SolanaMessageSigner.signMessage(privateKey: key, message: transactionMessage))

        let padded = transactionMessage + Data([0])
        let signed = try XCTUnwrap(SolanaMessageSigner.signMessage(privateKey: key, message: padded))
        XCTAssertEqual(signed.hexString, key.sign(digest: padded, curve: .ed25519)!.hexString)
    }
}
