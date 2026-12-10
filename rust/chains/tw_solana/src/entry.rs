// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

use crate::address::SolanaAddress;
use crate::compiler::SolanaCompiler;
use crate::modules::message_signer::SolanaMessageSigner;
use crate::modules::transaction_decoder::SolanaTransactionDecoder;
use crate::modules::transaction_util::SolanaTransactionUtil;
use crate::modules::wallet_connect::connector::SolanaWalletConnector;
use crate::signer::SolanaSigner;
use std::str::FromStr;
use tw_coin_entry::coin_context::CoinContext;
use tw_coin_entry::coin_entry::{CoinEntry, PublicKeyBytes, SignatureBytes};
use tw_coin_entry::derivation::Derivation;
use tw_coin_entry::error::prelude::*;
use tw_coin_entry::modules::json_signer::NoJsonSigner;
use tw_coin_entry::modules::plan_builder::NoPlanBuilder;
use tw_coin_entry::prefix::NoPrefix;
use tw_keypair::tw::PublicKey;
use tw_proto::Solana::Proto;

pub struct SolanaEntry;

impl CoinEntry for SolanaEntry {
    type AddressPrefix = NoPrefix;
    type Address = SolanaAddress;
    type SigningInput<'a> = Proto::SigningInput<'a>;
    type SigningOutput = Proto::SigningOutput<'static>;
    type PreSigningOutput = Proto::PreSigningOutput<'static>;

    // Optional modules:
    type JsonSigner = NoJsonSigner;
    type PlanBuilder = NoPlanBuilder;
    type MessageSigner = SolanaMessageSigner;
    type WalletConnector = SolanaWalletConnector;
    type TransactionDecoder = SolanaTransactionDecoder;
    type TransactionUtil = SolanaTransactionUtil;

    #[inline]
    fn parse_address(
        &self,
        _coin: &dyn CoinContext,
        address: &str,
        _prefix: Option<Self::AddressPrefix>,
    ) -> AddressResult<Self::Address> {
        SolanaAddress::from_str(address)
    }

    #[inline]
    fn parse_address_unchecked(&self, address: &str) -> AddressResult<Self::Address> {
        SolanaAddress::from_str(address)
    }

    #[inline]
    fn derive_address(
        &self,
        _coin: &dyn CoinContext,
        public_key: PublicKey,
        _derivation: Derivation,
        _prefix: Option<Self::AddressPrefix>,
    ) -> AddressResult<Self::Address> {
        SolanaAddress::with_public_key(&public_key)
    }

    #[inline]
    fn sign(&self, coin: &dyn CoinContext, input: Self::SigningInput<'_>) -> Self::SigningOutput {
        SolanaSigner::sign(coin, input)
    }

    #[inline]
    fn set_private_key<'a>(
        &self,
        input: &mut Self::SigningInput<'a>,
        private_key: &'a [u8],
    ) -> SigningResult<()> {
        let nonce_account_key = match input.transaction_type {
            Proto::mod_SigningInput::OneOftransaction_type::create_nonce_account(ref nonce) => {
                !nonce.nonce_account_private_key.is_empty()
            },
            _ => false,
        };
        if !input.private_key.is_empty()
            || !input.fee_payer_private_key.is_empty()
            || nonce_account_key
        {
            return SigningError::err(SigningErrorType::Error_invalid_params).context(
                "private_key, fee_payer_private_key and nonce_account_private_key must be empty",
            );
        }
        input.private_key = private_key.into();
        Ok(())
    }

    #[inline]
    fn preimage_hashes(
        &self,
        coin: &dyn CoinContext,
        input: Self::SigningInput<'_>,
    ) -> Self::PreSigningOutput {
        SolanaCompiler::preimage_hashes(coin, input)
    }

    #[inline]
    fn compile(
        &self,
        coin: &dyn CoinContext,
        input: Self::SigningInput<'_>,
        signatures: Vec<SignatureBytes>,
        public_keys: Vec<PublicKeyBytes>,
    ) -> Self::SigningOutput {
        SolanaCompiler::compile(coin, input, signatures, public_keys)
    }

    #[inline]
    fn message_signer(&self) -> Option<Self::MessageSigner> {
        Some(SolanaMessageSigner)
    }

    #[inline]
    fn wallet_connector(&self) -> Option<Self::WalletConnector> {
        Some(SolanaWalletConnector)
    }

    #[inline]
    fn transaction_decoder(&self) -> Option<Self::TransactionDecoder> {
        Some(SolanaTransactionDecoder)
    }

    #[inline]
    fn transaction_util(&self) -> Option<Self::TransactionUtil> {
        Some(SolanaTransactionUtil)
    }
}
