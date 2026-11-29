// SPDX-License-Identifier: Apache-2.0

#include "Bitcoin/Entry.h"
#include "Bitcoin/Script.h"
#include "Bitcoin/SigHashType.h"
#include "Bitcoin/Transaction.h"
#include "HexCoding.h"
#include "TestUtilities.h"
#include "proto/Bitcoin.pb.h"
#include <TrustWalletCore/TWAnySigner.h>
#include <TrustWalletCore/TWAnyAddress.h>
#include <TrustWalletCore/TWHDWallet.h>
#include <gtest/gtest.h>

namespace TW::Bitcoin {
namespace {

Proto::SigningInput xbtInput() {
    Proto::SigningInput input;
    const auto key = parse_hex("0000000000000000000000000000000000000000000000000000000000000001");
    auto script = parse_hex("0014751e76e8199196d454941c45d1b3a323f1433bd6");
    input.add_private_key(key.data(), key.size());
    input.set_to_address("1BgGZ9tcN4rm9KBzDn7KprQz87SZ26SAMH");
    input.set_change_address(input.to_address());
    input.set_amount(90000);
    input.set_byte_fee(1);
    for (int i = 0; i < 2; ++i) {
        auto* utxo = input.add_utxo();
        utxo->set_amount(50000);
        utxo->set_script(script.data(), script.size());
        utxo->mutable_out_point()->set_hash(std::string(32, static_cast<char>(i + 1)));
        utxo->mutable_out_point()->set_index(i);
        utxo->mutable_out_point()->set_sequence(UINT32_MAX);
    }
    return input;
}

TEST(BitcoinBlake2b, NativeSegwitReceiveAddress) {
    auto mnemonic = STRING("abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about");
    auto wallet = WRAP(TWHDWallet, TWHDWalletCreateWithMnemonic(mnemonic.get(), STRING("").get()));
    ASSERT_NE(wallet, nullptr);
    auto address = WRAPS(TWHDWalletGetAddressForCoin(wallet.get(), TWCoinTypeBitcoinBlake2b));
    EXPECT_STREQ(TWStringUTF8Bytes(address.get()), "bc1qcr8te4kr609gcawutmrza0j4xv80jy8z306fyu");
    EXPECT_TRUE(TWAnyAddressIsValid(address.get(), TWCoinTypeBitcoinBlake2b));
    EXPECT_FALSE(TWAnyAddressIsValid(STRING("invalid").get(), TWCoinTypeBitcoinBlake2b));
}

TEST(BitcoinBlake2b, SignAndPlanThroughPublicAPI) {
    auto input = xbtInput();
    Proto::TransactionPlan plan;
    ANY_PLAN(input, plan, TWCoinTypeBitcoinBlake2b);
    ASSERT_EQ(plan.error(), Common::Proto::OK);
    ASSERT_EQ(plan.utxos_size(), 2);
    Proto::SigningOutput output;
    ANY_SIGN(input, TWCoinTypeBitcoinBlake2b);
    ASSERT_EQ(output.error(), Common::Proto::OK);
    ASSERT_FALSE(output.encoded().empty());
    EXPECT_EQ(output.transaction().inputs_size(), 2);

    Entry entry;
    auto hashes = entry.preImageHashes(TWCoinTypeBitcoinBlake2b, data(input.SerializeAsString()));
    Proto::PreSigningOutput first;
    ASSERT_TRUE(first.ParseFromArray(hashes.data(), static_cast<int>(hashes.size())));
    ASSERT_EQ(first.hash_public_keys_size(), 2);
    const PrivateKey key(data(input.private_key(0)));
    const auto publicKey = key.getPublicKey(TWPublicKeyTypeSECP256k1);
    std::vector<Data> signatures;
    std::vector<PublicKey> publicKeys;
    for (const auto& item : first.hash_public_keys()) {
        signatures.push_back(key.signAsDER(data(item.data_hash())));
        publicKeys.push_back(publicKey);
    }
    Data compiledBytes;
    input.clear_private_key();
    entry.compile(TWCoinTypeBitcoinBlake2b, data(input.SerializeAsString()), signatures, publicKeys, compiledBytes);
    Proto::SigningOutput compiled;
    ASSERT_TRUE(compiled.ParseFromArray(compiledBytes.data(), static_cast<int>(compiledBytes.size())));
    ASSERT_EQ(compiled.error(), Common::Proto::OK);
    EXPECT_EQ(compiled.encoded(), output.encoded());

    // Changing the other input's value must invalidate the first signature, even
    // with all outputs kept identical by supplying the original transaction plan.
    *input.mutable_plan() = plan;
    input.mutable_plan()->mutable_utxos(1)->set_amount(51000);
    hashes = entry.preImageHashes(TWCoinTypeBitcoinBlake2b, data(input.SerializeAsString()));
    Proto::PreSigningOutput second;
    ASSERT_TRUE(second.ParseFromArray(hashes.data(), static_cast<int>(hashes.size())));
    ASSERT_EQ(second.hash_public_keys_size(), 2);
    EXPECT_NE(first.hash_public_keys(0).data_hash(), second.hash_public_keys(0).data_hash());
}

TEST(BitcoinBlake2b, UnifiedMessageVectors) {
    const Script legacy(parse_hex("76a914111111111111111111111111111111111111111188ac"));
    const Script witness(parse_hex("00142222222222222222222222222222222222222222"));
    const Script scriptCode(parse_hex("76a914222222222222222222222222222222222222222288ac"));
    UTXO first;
    first.outPoint = OutPoint(Data(32, 1), 0);
    first.amount = 60000;
    first.script = legacy;
    UTXO second;
    second.outPoint = OutPoint(Data(32, 2), 3);
    second.amount = 100000;
    second.script = witness;
    UTXOs spent;
    spent.push_back(first);
    spent.push_back(second);
    Transaction tx(2, 42);
    tx.inputs.emplace_back(first.outPoint, Script(), 0xfffffffd);
    tx.inputs.emplace_back(second.outPoint, Script(), 10);
    tx.outputs.emplace_back(158000, legacy);
    const auto prefix = tx.unifiedSighashPrefix(spent);
    EXPECT_EQ(hex(tx.unifiedSighash(prefix, legacy, 0, BASE)), "6b31dbff8d6670577f21436881dd6e2f6fe012c7526f5e350394ea26d8bd4437");
    EXPECT_EQ(hex(tx.unifiedSighash(prefix, scriptCode, 1, WITNESS_V0)), "34c82a4084c9bc83642119db7dfa727d6d32ef8e781a505974323f2146c358ea");

    std::swap(spent[0], spent[1]);
    EXPECT_THROW(tx.unifiedSighashPrefix(spent), std::invalid_argument);
    spent.pop_back();
    EXPECT_THROW(tx.unifiedSighashPrefix(spent), std::invalid_argument);
}

TEST(BitcoinBlake2b, RejectUnsafeSigningModes) {
    auto input = xbtInput();
    Proto::SigningOutput output;
    for (auto hashType : {1, 0x41, 0x81}) {
        input.set_hash_type(hashType);
        ANY_SIGN(input, TWCoinTypeBitcoinBlake2b);
        EXPECT_EQ(output.error(), Common::Proto::Error_invalid_params);
        EXPECT_TRUE(output.encoded().empty());
    }
    input.clear_hash_type();
    input.mutable_signing_v2();
    ANY_SIGN(input, TWCoinTypeBitcoinBlake2b);
    EXPECT_EQ(output.error(), Common::Proto::Error_invalid_params);
    input.clear_signing_v2();
    input.set_coin_type(TWCoinTypeLitecoin);
    ANY_SIGN(input, TWCoinTypeBitcoinBlake2b);
    EXPECT_EQ(output.error(), Common::Proto::Error_invalid_params);
    EXPECT_EQ(hashTypeForCoin(TWCoinTypeBitcoinBlake2b), 0x21);
    EXPECT_EQ(hashTypeForCoin(TWCoinTypeBitcoin), 1);
}

} // namespace
} // namespace TW::Bitcoin
