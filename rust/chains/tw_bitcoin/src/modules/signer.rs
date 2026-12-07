// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

use crate::context::BitcoinSigningContext;
use crate::modules::protobuf_builder::ProtobufBuilder;
use crate::modules::psbt_request::{PsbtRequest, PsbtRequestHandler};
use crate::modules::signing_request::SigningRequestBuilder;
use std::borrow::Cow;
use std::marker::PhantomData;
use tw_coin_entry::coin_context::CoinContext;
use tw_coin_entry::error::prelude::*;
use tw_coin_entry::signing_output_error;
use tw_keypair::{ecdsa, schnorr};
use tw_proto::BitcoinV2::Proto;
use tw_utxo::encode::Encodable;
use tw_utxo::modules::keys_manager::KeysManager;
use tw_utxo::modules::tx_planner::TxPlanner;
use tw_utxo::modules::tx_signer::TxSigner;
use tw_utxo::modules::utxo_selector::SelectResult;
use tw_utxo::signing_mode::SigningMethod;
use tw_utxo::transaction::transaction_interface::TransactionInterface;
use tw_utxo::transaction::unsigned_transaction::UnsignedTransaction;

/// Sets `private_key` as the only key that signs `input` (every input and the change output then
/// use that key's address). Fails if `input` already carries private keys.
pub fn set_private_key<'a>(
    input: &mut Proto::SigningInput<'a>,
    private_key: &'a [u8],
) -> SigningResult<()> {
    if !input.private_keys.is_empty() {
        return SigningError::err(SigningErrorType::Error_invalid_params)
            .context("private_keys must be empty");
    }
    input.private_keys.push(Cow::Borrowed(private_key));
    Ok(())
}

pub struct BitcoinSigner<Context: BitcoinSigningContext> {
    _phantom: PhantomData<Context>,
}

impl<Context: BitcoinSigningContext> BitcoinSigner<Context> {
    pub fn sign(
        coin: &dyn CoinContext,
        input: &Proto::SigningInput<'_>,
    ) -> Proto::SigningOutput<'static> {
        Self::sign_impl(coin, input)
            .unwrap_or_else(|e| signing_output_error!(Proto::SigningOutput, e))
    }

    pub fn sign_impl(
        coin: &dyn CoinContext,
        input: &Proto::SigningInput,
    ) -> SigningResult<Proto::SigningOutput<'static>> {
        use Proto::mod_SigningInput::OneOftransaction as TransactionType;

        match input.transaction {
            TransactionType::builder(ref tx) => Self::sign_with_tx_builder(coin, input, tx),
            TransactionType::psbt(ref psbt) => Self::sign_psbt(coin, input, psbt),
            TransactionType::None => SigningError::err(SigningErrorType::Error_invalid_params)
                .context("Either `TransactionBuilder` or `Psbt` should be set"),
        }
    }

    pub fn sign_with_tx_builder(
        coin: &dyn CoinContext,
        input: &Proto::SigningInput,
        tx_builder_input: &Proto::TransactionBuilder,
    ) -> SigningResult<Proto::SigningOutput<'static>> {
        let request = Context::SigningRequestBuilder::build(coin, input, tx_builder_input)?;
        let SelectResult { unsigned_tx, plan } = TxPlanner::plan(request)?;

        let keys_manager = Self::keys_manager_for_tx(
            &input.private_keys,
            &unsigned_tx,
            input.dangerous_use_fixed_schnorr_rng,
        )?;

        let signed_tx =
            TxSigner::sign_tx(unsigned_tx, &keys_manager).context("Error signing transaction")?;

        Ok(Proto::SigningOutput {
            transaction: Context::ProtobufBuilder::tx_to_proto(&signed_tx),
            encoded: Cow::from(signed_tx.encode_out()),
            txid: Cow::from(signed_tx.txid(Context::TX_HASHER)),
            // `vsize` could have been changed after the transaction being signed.
            vsize: signed_tx.vsize() as u64,
            // `fee` should haven't been changed since it's a difference between `sum(inputs)` and `sum(outputs)`.
            fee: plan.fee_estimate,
            weight: signed_tx.weight() as u64,
            ..Proto::SigningOutput::default()
        })
    }

    pub fn sign_psbt(
        coin: &dyn CoinContext,
        input: &Proto::SigningInput,
        psbt_input: &Proto::Psbt,
    ) -> SigningResult<Proto::SigningOutput<'static>> {
        let PsbtRequest {
            mut psbt,
            unsigned_tx,
            ..
        } = Context::PsbtRequestHandler::parse_request(coin, input, psbt_input)?;

        let fee = unsigned_tx.fee()?;

        let keys_manager = Self::keys_manager_for_tx(
            &input.private_keys,
            &unsigned_tx,
            input.dangerous_use_fixed_schnorr_rng,
        )?;

        let signed_tx =
            TxSigner::sign_tx(unsigned_tx, &keys_manager).context("Error signing transaction")?;

        Context::PsbtRequestHandler::update_signed(&mut psbt, &signed_tx)?;

        Ok(Proto::SigningOutput {
            transaction: Context::ProtobufBuilder::tx_to_proto(&signed_tx),
            encoded: Cow::from(signed_tx.encode_out()),
            txid: Cow::from(signed_tx.txid(Context::TX_HASHER)),
            // `vsize` could have been changed after the transaction being signed.
            vsize: signed_tx.vsize() as u64,
            fee,
            weight: signed_tx.weight() as u64,
            psbt: Some(Proto::Psbt {
                psbt: Cow::from(Context::PsbtRequestHandler::serialize_psbt(&psbt)?),
            }),
            ..Proto::SigningOutput::default()
        })
    }

    fn keys_manager_for_tx<P>(
        private_keys: &[P],
        unsigned_tx: &UnsignedTransaction<Context::Transaction>,
        dangerous_use_fixed_schnorr_rng: bool,
    ) -> SigningResult<KeysManager>
    where
        P: AsRef<[u8]>,
    {
        let has_taproot = unsigned_tx
            .input_args()
            .iter()
            .any(|utxo_args| utxo_args.signing_method == SigningMethod::Taproot);

        let mut keys_manager = KeysManager::default();

        // Parse private keys and put them to the keys manager.
        for private in private_keys.iter() {
            let ecdsa_private = ecdsa::secp256k1::PrivateKey::try_from(private.as_ref())
                .into_tw()
                .context("Invalid ecdsa secp256k1 private key")?;
            keys_manager.add_ecdsa_private(ecdsa_private);

            if has_taproot {
                let schnorr_private = schnorr::PrivateKey::try_from(private.as_ref())
                    .into_tw()
                    .context("Invalid schnorr private key")?;

                if dangerous_use_fixed_schnorr_rng {
                    keys_manager.add_schnorr_private(schnorr_private.no_aux_rand());
                } else {
                    keys_manager.add_schnorr_private(schnorr_private);
                }
            }
        }

        Ok(keys_manager)
    }
}
