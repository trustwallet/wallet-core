// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.
//
// Signing a BitcoinV2 transaction with a StoredKey account (the key never leaves the library) through
// the C interface: each result must be byte-identical to signing with the exported key.

#include "HexCoding.h"
#include "proto/Bitcoin.pb.h"
#include "proto/BitcoinV2.pb.h"

#include <TrustWalletCore/TWAccount.h>

#include "TestUtilities.h"
#include <gtest/gtest.h>

namespace TW::Bitcoin::sealed_signer_tests {

static const char* gMnemonic = "team engine square letter hero song dizzy scrub tornado fabric divert saddle";

struct ChainInfo {
    uint32_t p2pkh;
    uint32_t p2sh;
    const char* hrp;
    uint32_t sighash = 1; // SIGHASH_ALL; Bitcoin Cash uses ALL | FORKID (0x41)
};

// A StoredKey from the mnemonic with the default account of `coin`.
struct MnemonicAccount {
    std::shared_ptr<TWData> password = WRAPD(TWDataCreateWithBytes(reinterpret_cast<const uint8_t*>("password"), 8));
    std::shared_ptr<TWStoredKey> key;
    std::shared_ptr<TWString> address;
    Data publicKey;
    Data privateKey;

    explicit MnemonicAccount(TWCoinType coin) {
        key = WRAP(TWStoredKey, TWStoredKeyImportHDWallet(STRING(gMnemonic).get(), STRING("name").get(), password.get(), coin));
        const auto account = WRAP(TWAccount, TWStoredKeyAccountForCoin(key.get(), coin, nullptr));
        address = WRAPS(TWAccountAddress(account.get()));
        publicKey = parse_hex(TWStringUTF8Bytes(WRAPS(TWAccountPublicKey(account.get())).get()));
        const auto exported = WRAP(TWPrivateKey, TWStoredKeyPrivateKey(key.get(), coin, password.get()));
        privateKey = *reinterpret_cast<const Data*>(WRAPD(TWPrivateKeyData(exported.get())).get());
    }
};

// The app's BitcoinV2 transfer: two UTXOs of the account's address, change back to it.
static Proto::SigningInput transferInput(TWCoinType coin, const MnemonicAccount& account, const ChainInfo& chain) {
    BitcoinV2::Proto::SigningInput v2;
    v2.add_public_keys(account.publicKey.data(), account.publicKey.size());
    v2.mutable_chain_info()->set_p2pkh_prefix(chain.p2pkh);
    v2.mutable_chain_info()->set_p2sh_prefix(chain.p2sh);
    v2.mutable_chain_info()->set_hrp(chain.hrp);

    auto& builder = *v2.mutable_builder();
    builder.set_version(BitcoinV2::Proto::TransactionVersion::UseDefault);
    builder.set_input_selector(BitcoinV2::Proto::InputSelector::SelectDescending);
    builder.set_fee_per_vb(10);
    builder.set_fixed_dust_threshold(546);
    if (coin == TWCoinTypeZcash) {
        const auto nu6BranchId = parse_hex("5510e7c8");
        builder.mutable_zcash_extra_data()->set_branch_id(nu6BranchId.data(), nu6BranchId.size());
    }
    const std::string address = TWStringUTF8Bytes(account.address.get());
    for (const auto& [txId, value] : {std::pair{"d15d38de9a619809b575532a235d23947c4ff7d219d3feb6c5b6105d23360f4e", 60000},
                                      std::pair{"089098890d2653567b9e8df2d1fbe5c3c8bf1910ca7184e301db0ad3b495c88e", 50000}}) {
        auto& in = *builder.add_inputs();
        const auto hash = parse_hex(txId);
        in.mutable_out_point()->set_hash(hash.data(), hash.size());
        in.mutable_out_point()->set_vout(static_cast<uint32_t>(builder.inputs_size() - 1));
        in.set_value(value);
        in.set_sighash_type(chain.sighash);
        in.mutable_sequence()->set_sequence(0xffffffff);
        in.set_receiver_address(address);
    }
    auto& out = *builder.add_outputs();
    out.set_value(90000);
    out.set_to_address(address);
    builder.mutable_change_output()->set_to_address(address);

    Proto::SigningInput input;
    input.set_coin_type(static_cast<uint32_t>(coin));
    *input.mutable_signing_v2() = v2;
    return input;
}

// One coin per signer that implements it (Bitcoin, Bitcoin Cash, Groestlcoin, Zcash, Decred).
TEST(TWSealedSignerBitcoin, SignTransaction) {
    const std::vector<std::pair<TWCoinType, ChainInfo>> coins = {
        {TWCoinTypeBitcoin, {0, 5, "bc"}},
        {TWCoinTypeBitcoinCash, {0, 5, "bitcoincash", 0x41}},
        {TWCoinTypeGroestlcoin, {36, 5, "grs"}},
        {TWCoinTypeZcash, {184, 189, ""}},
        {TWCoinTypeDecred, {63, 26, ""}},
    };
    for (const auto& [coin, chain] : coins) {
        SCOPED_TRACE(coin);
        const MnemonicAccount account(coin);
        auto input = transferInput(coin, account, chain);

        Proto::SigningOutput output;
        TWStoredKeyError storedKeyError = TWStoredKeyErrorInternal;
        ANY_SIGN_WITH_STORED_KEY(input, coin, account.key.get(), account.address.get(), account.password.get());
        ASSERT_EQ(storedKeyError, TWStoredKeyErrorOk);
        const auto withStoredKey = output.SerializeAsString();
        // Decred puts the result in its own SigningOutput, at another field.
        if (coin != TWCoinTypeDecred) {
            EXPECT_EQ(output.signing_result_v2().error(), Common::Proto::OK) << output.signing_result_v2().error_message();
            EXPECT_FALSE(output.signing_result_v2().encoded().empty());
        }

        input.mutable_signing_v2()->add_private_keys(account.privateKey.data(), account.privateKey.size());
        output.Clear();
        ANY_SIGN(input, coin);
        EXPECT_EQ(hex(withStoredKey), hex(output.SerializeAsString()));
    }
}

// Refused: a key in either `private_key` or `signing_v2.private_keys`, no `signing_v2`, and a
// `coin_type` naming another coin (one coin's key would sign another coin's scripts).
TEST(TWSealedSignerBitcoin, SignTransactionRefusesInvalidInput) {
    const MnemonicAccount account(TWCoinTypeBitcoin);
    const auto valid = transferInput(TWCoinTypeBitcoin, account, {0, 5, "bc"});

    auto withKey = valid;
    withKey.add_private_key(account.privateKey.data(), account.privateKey.size());
    auto withV2Key = valid;
    withV2Key.mutable_signing_v2()->add_private_keys(account.privateKey.data(), account.privateKey.size());
    auto withoutV2 = valid;
    withoutV2.clear_signing_v2();
    auto otherCoin = valid;
    otherCoin.set_coin_type(TWCoinTypeLitecoin);

    for (const auto& input : {withKey, withV2Key, withoutV2, otherCoin}) {
        Proto::SigningOutput output;
        TWStoredKeyError storedKeyError = TWStoredKeyErrorOk;
        ANY_SIGN_WITH_STORED_KEY(input, TWCoinTypeBitcoin, account.key.get(), account.address.get(), account.password.get());
        EXPECT_EQ(storedKeyError, TWStoredKeyErrorInvalidInput);
    }
}

} // namespace TW::Bitcoin::sealed_signer_tests
