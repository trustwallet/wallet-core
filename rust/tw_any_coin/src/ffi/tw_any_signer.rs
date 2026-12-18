// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#![allow(clippy::missing_safety_doc)]

use crate::any_signer::AnySigner;
use tw_coin_registry::coin_type::CoinType;
use tw_memory::ffi::tw_data::TWData;
use tw_memory::ffi::RawPtrTrait;
use tw_misc::try_or_else;

/// Signs a transaction specified by the signing input and coin type.
///
/// \param input The serialized data of a signing input (e.g. TW.Bitcoin.Proto.SigningInput).
/// \param coin The given coin type to sign the transaction for.
/// \return The serialized data of a `SigningOutput` proto object. (e.g. TW.Bitcoin.Proto.SigningOutput).
#[no_mangle]
pub unsafe extern "C" fn tw_any_signer_sign(input: *const TWData, coin: u32) -> *mut TWData {
    let input = try_or_else!(TWData::from_ptr_as_ref(input), std::ptr::null_mut);
    let coin = try_or_else!(CoinType::try_from(coin), std::ptr::null_mut);

    AnySigner::sign(input.as_slice(), coin)
        .map(|output| TWData::from(output).into_ptr())
        .unwrap_or_else(|_| std::ptr::null_mut())
}

/// Signs a transaction specified by the signing input and coin type with `private_key`. The signing
/// input must not carry a private key of its own.
///
/// \param input The serialized data of a signing input (e.g. TW.Ethereum.Proto.SigningInput).
/// \param coin The given coin type to sign the transaction for.
/// \param private_key The private key that signs the transaction.
/// \return The serialized data of a `SigningOutput` proto object, or null if the coin does not
/// support it, the input does not parse or the input carries a private key.
#[no_mangle]
pub unsafe extern "C" fn tw_any_signer_sign_with_private_key(
    input: *const TWData,
    coin: u32,
    private_key: *const TWData,
) -> *mut TWData {
    let input = try_or_else!(TWData::from_ptr_as_ref(input), std::ptr::null_mut);
    let coin = try_or_else!(CoinType::try_from(coin), std::ptr::null_mut);
    let private_key = try_or_else!(TWData::from_ptr_as_ref(private_key), std::ptr::null_mut);

    AnySigner::sign_with_private_key(input.as_slice(), coin, private_key.as_slice())
        .map(|output| TWData::from(output).into_ptr())
        .unwrap_or_else(|_| std::ptr::null_mut())
}

/// Plans a transaction (for UTXO chains only).
///
/// \param input The serialized data of a signing input
/// \param coin The given coin type to plan the transaction for.
/// \return The serialized data of a `TransactionPlan` proto object.
#[no_mangle]
pub unsafe extern "C" fn tw_any_signer_plan(input: *const TWData, coin: u32) -> *mut TWData {
    let input = try_or_else!(TWData::from_ptr_as_ref(input), std::ptr::null_mut);
    let coin = try_or_else!(CoinType::try_from(coin), std::ptr::null_mut);

    AnySigner::plan(input.as_slice(), coin)
        .map(|output| TWData::from(output).into_ptr())
        .unwrap_or_else(|_| std::ptr::null_mut())
}
