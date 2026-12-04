// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

use tw_coin_entry::error::prelude::*;
use tw_coin_registry::coin_type::CoinType;
use tw_coin_registry::dispatcher::coin_dispatcher;
use tw_memory::Data;

/// Represents a signer to sign transactions for any blockchain.
pub struct AnySigner;

impl AnySigner {
    /// Signs a transaction specified by the signing input and coin type.
    #[inline]
    pub fn sign(input: &[u8], coin: CoinType) -> SigningResult<Data> {
        let (ctx, entry) = coin_dispatcher(coin)?;
        entry.sign(&ctx, input).map_err(SigningError::from)
    }

    /// Signs a transaction specified by the signing input, which carries no private key, and coin
    /// type with `private_key`.
    #[inline]
    pub fn sign_with_private_key(
        input: &[u8],
        coin: CoinType,
        private_key: &[u8],
    ) -> SigningResult<Data> {
        let (ctx, entry) = coin_dispatcher(coin)?;
        entry.sign_with_private_key(&ctx, input, private_key)
    }

    /// Planning, for UTXO chains, in preparation for signing
    /// It is optional, only UTXO chains need it, default impl. leaves empty result.
    #[inline]
    pub fn plan(input: &[u8], coin: CoinType) -> SigningResult<Data> {
        let (ctx, entry) = coin_dispatcher(coin)?;
        entry.plan(&ctx, input)
    }
}
