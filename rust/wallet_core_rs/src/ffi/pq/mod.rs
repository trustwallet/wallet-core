// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#![allow(clippy::missing_safety_doc)]

//! C ABI for the Quantova QCore post quantum suite. Every entry is stateless and byte in byte out,
//! so the C++ core and the language layers reach signing, verification, recovery and backup sealing
//! without holding a Rust object. Entropy comes from the caller, so a host with no generator can
//! drive it and a fixed entropy gives a fixed result.

use tw_macros::tw_ffi;
use tw_memory::ffi::tw_data::TWData;
use tw_memory::ffi::tw_string::TWString;
use tw_memory::ffi::{Nonnull, NullableMut, RawPtrTrait};
use tw_misc::try_or_else;
use tw_pq::account::QCoreAccount;
use tw_pq::kem::{HybridKem, HybridKemPublicKey};
use tw_pq::seal::{open, seal_with_entropy};
use tw_pq::slh::{verify_with_context as slh_verify_ctx, SlhAccount, SlhPublicKey};
use tw_pq::{verify_with_context as pq_verify_ctx, HybridAccount, HybridPublicKey};

/// Derive a hybrid account from the wallet seed and return its Q2 private key blob.
///
/// \param seed *non-null* byte array, the wallet master seed.
/// \param account the account index.
/// \return the Q2 private key blob, or null on error. The returned object needs to be deleted after use.
#[tw_ffi(ty = static_function, class = TWQCore, name = AccountFromSeed)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_account_from_seed(
    seed: Nonnull<TWData>,
    account: i32,
) -> NullableMut<TWData> {
    let seed = try_or_else!(TWData::from_ptr_as_ref(seed), std::ptr::null_mut);
    let account = try_or_else!(u32::try_from(account).ok(), std::ptr::null_mut);
    let acct = try_or_else!(
        HybridAccount::from_seed(seed.as_slice(), account),
        std::ptr::null_mut
    );
    TWData::from(acct.to_q2_secret()).into_ptr()
}

/// Return the hybrid public key bytes for a Q2 private key blob.
///
/// \param q2_secret *non-null* byte array, a Q2 private key blob.
/// \return the hybrid public key bytes, or null on error. The returned object needs to be deleted after use.
#[tw_ffi(ty = static_function, class = TWQCore, name = PublicKey)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_public_key(q2_secret: Nonnull<TWData>) -> NullableMut<TWData> {
    let q2 = try_or_else!(TWData::from_ptr_as_ref(q2_secret), std::ptr::null_mut);
    let acct = try_or_else!(
        HybridAccount::from_q2_secret(q2.as_slice()),
        std::ptr::null_mut
    );
    TWData::from(acct.public_key().to_bytes()).into_ptr()
}

/// Return the Quantova Q1 address for a Q2 private key blob.
///
/// \param q2_secret *non-null* byte array, a Q2 private key blob.
/// \return the Q1 address string, or null on error. The returned object needs to be deleted after use.
#[tw_ffi(ty = static_function, class = TWQCore, name = Address)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_address(q2_secret: Nonnull<TWData>) -> NullableMut<TWString> {
    let q2 = try_or_else!(TWData::from_ptr_as_ref(q2_secret), std::ptr::null_mut);
    let acct = try_or_else!(
        HybridAccount::from_q2_secret(q2.as_slice()),
        std::ptr::null_mut
    );
    TWString::from(acct.public_key().q1_address()).into_ptr()
}

/// Sign a message with a Q2 private key blob, producing the hybrid envelope.
///
/// \param q2_secret *non-null* byte array, a Q2 private key blob.
/// \param message *non-null* byte array, the message to sign.
/// \param entropy *non-null* byte array, caller entropy for the post quantum part.
/// \param context *non-null* byte array, a domain context bound into the signature, for example a chain id.
/// \return the signature envelope, or null on error. The returned object needs to be deleted after use.
#[tw_ffi(ty = static_function, class = TWQCore, name = Sign)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_sign(
    q2_secret: Nonnull<TWData>,
    message: Nonnull<TWData>,
    entropy: Nonnull<TWData>,
    context: Nonnull<TWData>,
) -> NullableMut<TWData> {
    let q2 = try_or_else!(TWData::from_ptr_as_ref(q2_secret), std::ptr::null_mut);
    let message = try_or_else!(TWData::from_ptr_as_ref(message), std::ptr::null_mut);
    let entropy = try_or_else!(TWData::from_ptr_as_ref(entropy), std::ptr::null_mut);
    let context = try_or_else!(TWData::from_ptr_as_ref(context), std::ptr::null_mut);
    let acct = try_or_else!(
        HybridAccount::from_q2_secret(q2.as_slice()),
        std::ptr::null_mut
    );
    let sig = try_or_else!(
        acct.sign_with_entropy_context(entropy.as_slice(), message.as_slice(), context.as_slice()),
        std::ptr::null_mut
    );
    TWData::from(sig).into_ptr()
}

/// Verify a hybrid signature. Both the classical and the post quantum part must pass.
///
/// \param public_key *non-null* byte array, the hybrid public key bytes.
/// \param message *non-null* byte array, the signed message.
/// \param envelope *non-null* byte array, the signature envelope.
/// \param context *non-null* byte array, the same domain context the signature was made under.
/// \return true only when both parts verify. Any unreadable input returns false, so a caller fails closed.
#[tw_ffi(ty = static_function, class = TWQCore, name = Verify)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_verify(
    public_key: Nonnull<TWData>,
    message: Nonnull<TWData>,
    envelope: Nonnull<TWData>,
    context: Nonnull<TWData>,
) -> bool {
    let public_key = match TWData::from_ptr_as_ref(public_key) {
        Some(d) => d,
        None => return false,
    };
    let message = match TWData::from_ptr_as_ref(message) {
        Some(d) => d,
        None => return false,
    };
    let envelope = match TWData::from_ptr_as_ref(envelope) {
        Some(d) => d,
        None => return false,
    };
    let context = match TWData::from_ptr_as_ref(context) {
        Some(d) => d,
        None => return false,
    };
    let pk = match HybridPublicKey::from_bytes(public_key.as_slice()) {
        Ok(pk) => pk,
        Err(_) => return false,
    };
    pq_verify_ctx(
        &pk,
        message.as_slice(),
        envelope.as_slice(),
        context.as_slice(),
    )
    .unwrap_or(false)
}

/// Return the hybrid encapsulation public key derived from the wallet seed, the key a sender seals to.
///
/// \param seed *non-null* byte array, the wallet master seed.
/// \param account the account index.
/// \return the encapsulation public key bytes, or null on error. The returned object needs to be deleted after use.
#[tw_ffi(ty = static_function, class = TWQCore, name = EncryptionPublicKey)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_encryption_public_key(
    seed: Nonnull<TWData>,
    account: i32,
) -> NullableMut<TWData> {
    let seed = try_or_else!(TWData::from_ptr_as_ref(seed), std::ptr::null_mut);
    let account = try_or_else!(u32::try_from(account).ok(), std::ptr::null_mut);
    let kem = try_or_else!(
        HybridKem::from_seed(seed.as_slice(), account),
        std::ptr::null_mut
    );
    TWData::from(kem.public_key().to_bytes()).into_ptr()
}

/// Seal backup material to a recipient encapsulation public key.
///
/// \param recipient_public_key *non-null* byte array, the recipient encapsulation public key bytes.
/// \param plaintext *non-null* byte array, the material to seal.
/// \param entropy *non-null* byte array, caller entropy for the encapsulation.
/// \return the sealed blob, or null on error. The returned object needs to be deleted after use.
#[tw_ffi(ty = static_function, class = TWQCore, name = Seal)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_seal(
    recipient_public_key: Nonnull<TWData>,
    plaintext: Nonnull<TWData>,
    entropy: Nonnull<TWData>,
) -> NullableMut<TWData> {
    let recipient = try_or_else!(
        TWData::from_ptr_as_ref(recipient_public_key),
        std::ptr::null_mut
    );
    let plaintext = try_or_else!(TWData::from_ptr_as_ref(plaintext), std::ptr::null_mut);
    let entropy = try_or_else!(TWData::from_ptr_as_ref(entropy), std::ptr::null_mut);
    let recipient = try_or_else!(
        HybridKemPublicKey::from_bytes(recipient.as_slice()),
        std::ptr::null_mut
    );
    let blob = try_or_else!(
        seal_with_entropy(&recipient, plaintext.as_slice(), entropy.as_slice()),
        std::ptr::null_mut
    );
    TWData::from(blob).into_ptr()
}

/// Open a sealed blob with the recipient hybrid key derived from the wallet seed.
///
/// \param seed *non-null* byte array, the wallet master seed.
/// \param account the account index.
/// \param sealed *non-null* byte array, the sealed blob.
/// \return the recovered material, or null when the blob is tampered or the recipient is wrong.
///         The returned object needs to be deleted after use.
#[tw_ffi(ty = static_function, class = TWQCore, name = Open)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_open(
    seed: Nonnull<TWData>,
    account: i32,
    sealed: Nonnull<TWData>,
) -> NullableMut<TWData> {
    let seed = try_or_else!(TWData::from_ptr_as_ref(seed), std::ptr::null_mut);
    let account = try_or_else!(u32::try_from(account).ok(), std::ptr::null_mut);
    let sealed = try_or_else!(TWData::from_ptr_as_ref(sealed), std::ptr::null_mut);
    let kem = try_or_else!(
        HybridKem::from_seed(seed.as_slice(), account),
        std::ptr::null_mut
    );
    let material = try_or_else!(open(&kem, sealed.as_slice()), std::ptr::null_mut);
    TWData::from(material).into_ptr()
}

/// Seal any asset's key material under the QCore account derived from the wallet seed. A wallet seals
/// every chain's stored secret this way to make its whole backup quantum secure.
///
/// \param seed *non-null* byte array, the wallet master seed.
/// \param account the account index.
/// \param material *non-null* byte array, the key material to protect.
/// \param entropy *non-null* byte array, caller entropy, at least 32 bytes.
/// \return the sealed blob, or null on error. The returned object needs to be deleted after use.
#[tw_ffi(ty = static_function, class = TWQCore, name = BackupKey)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_backup_key(
    seed: Nonnull<TWData>,
    account: i32,
    material: Nonnull<TWData>,
    entropy: Nonnull<TWData>,
) -> NullableMut<TWData> {
    let seed = try_or_else!(TWData::from_ptr_as_ref(seed), std::ptr::null_mut);
    let account = try_or_else!(u32::try_from(account).ok(), std::ptr::null_mut);
    let material = try_or_else!(TWData::from_ptr_as_ref(material), std::ptr::null_mut);
    let entropy = try_or_else!(TWData::from_ptr_as_ref(entropy), std::ptr::null_mut);
    let acct = try_or_else!(
        QCoreAccount::from_seed(seed.as_slice(), account),
        std::ptr::null_mut
    );
    let sealed = try_or_else!(
        acct.seal_backup(material.as_slice(), entropy.as_slice()),
        std::ptr::null_mut
    );
    TWData::from(sealed).into_ptr()
}

/// Restore asset key material sealed by BackupKey, using the QCore account derived from the seed.
///
/// \param seed *non-null* byte array, the wallet master seed.
/// \param account the account index.
/// \param sealed *non-null* byte array, the sealed blob.
/// \return the recovered material, or null when the blob is tampered or the account is wrong.
///         The returned object needs to be deleted after use.
#[tw_ffi(ty = static_function, class = TWQCore, name = RestoreKey)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_restore_key(
    seed: Nonnull<TWData>,
    account: i32,
    sealed: Nonnull<TWData>,
) -> NullableMut<TWData> {
    let seed = try_or_else!(TWData::from_ptr_as_ref(seed), std::ptr::null_mut);
    let account = try_or_else!(u32::try_from(account).ok(), std::ptr::null_mut);
    let sealed = try_or_else!(TWData::from_ptr_as_ref(sealed), std::ptr::null_mut);
    let acct = try_or_else!(
        QCoreAccount::from_seed(seed.as_slice(), account),
        std::ptr::null_mut
    );
    let material = try_or_else!(acct.open_backup(sealed.as_slice()), std::ptr::null_mut);
    TWData::from(material).into_ptr()
}

/// The hash based SLH-DSA Q1 address for an account derived from the wallet seed, for assets or users
/// that prefer a hash based signature family over the lattice one.
///
/// \param seed *non-null* byte array, the wallet master seed.
/// \param account the account index.
/// \return the Q1 address string, or null on error. The returned object needs to be deleted after use.
#[tw_ffi(ty = static_function, class = TWQCore, name = SlhAddress)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_slh_address(
    seed: Nonnull<TWData>,
    account: i32,
) -> NullableMut<TWString> {
    let seed = try_or_else!(TWData::from_ptr_as_ref(seed), std::ptr::null_mut);
    let account = try_or_else!(u32::try_from(account).ok(), std::ptr::null_mut);
    let acct = try_or_else!(
        SlhAccount::from_seed(seed.as_slice(), account),
        std::ptr::null_mut
    );
    TWString::from(acct.public_key().q1_address()).into_ptr()
}

/// The hash based SLH-DSA hybrid public key for an account derived from the wallet seed.
///
/// \param seed *non-null* byte array, the wallet master seed.
/// \param account the account index.
/// \return the public key bytes, or null on error. The returned object needs to be deleted after use.
#[tw_ffi(ty = static_function, class = TWQCore, name = SlhPublicKey)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_slh_public_key(
    seed: Nonnull<TWData>,
    account: i32,
) -> NullableMut<TWData> {
    let seed = try_or_else!(TWData::from_ptr_as_ref(seed), std::ptr::null_mut);
    let account = try_or_else!(u32::try_from(account).ok(), std::ptr::null_mut);
    let acct = try_or_else!(
        SlhAccount::from_seed(seed.as_slice(), account),
        std::ptr::null_mut
    );
    TWData::from(acct.public_key().to_bytes()).into_ptr()
}

/// Sign a message with the hash based SLH-DSA hybrid account derived from the wallet seed.
///
/// \param seed *non-null* byte array, the wallet master seed.
/// \param account the account index.
/// \param message *non-null* byte array, the message to sign.
/// \param entropy *non-null* byte array, caller entropy, at least 32 bytes.
/// \param context *non-null* byte array, a domain context bound into the signature, for example a chain id.
/// \return the signature envelope, or null on error. The returned object needs to be deleted after use.
#[tw_ffi(ty = static_function, class = TWQCore, name = SlhSign)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_slh_sign(
    seed: Nonnull<TWData>,
    account: i32,
    message: Nonnull<TWData>,
    entropy: Nonnull<TWData>,
    context: Nonnull<TWData>,
) -> NullableMut<TWData> {
    let seed = try_or_else!(TWData::from_ptr_as_ref(seed), std::ptr::null_mut);
    let account = try_or_else!(u32::try_from(account).ok(), std::ptr::null_mut);
    let message = try_or_else!(TWData::from_ptr_as_ref(message), std::ptr::null_mut);
    let entropy = try_or_else!(TWData::from_ptr_as_ref(entropy), std::ptr::null_mut);
    let context = try_or_else!(TWData::from_ptr_as_ref(context), std::ptr::null_mut);
    let acct = try_or_else!(
        SlhAccount::from_seed(seed.as_slice(), account),
        std::ptr::null_mut
    );
    let sig = try_or_else!(
        acct.sign_with_entropy_context(entropy.as_slice(), message.as_slice(), context.as_slice()),
        std::ptr::null_mut
    );
    TWData::from(sig).into_ptr()
}

/// Verify a hash based SLH-DSA hybrid signature. Both the classical and the hash based part must pass.
///
/// \param public_key *non-null* byte array, the SLH-DSA hybrid public key bytes.
/// \param message *non-null* byte array, the signed message.
/// \param envelope *non-null* byte array, the signature envelope.
/// \param context *non-null* byte array, the same domain context the signature was made under.
/// \return true only when both parts verify. Any unreadable input returns false, so a caller fails closed.
#[tw_ffi(ty = static_function, class = TWQCore, name = SlhVerify)]
#[no_mangle]
pub unsafe extern "C" fn tw_qcore_slh_verify(
    public_key: Nonnull<TWData>,
    message: Nonnull<TWData>,
    envelope: Nonnull<TWData>,
    context: Nonnull<TWData>,
) -> bool {
    let public_key = match TWData::from_ptr_as_ref(public_key) {
        Some(d) => d,
        None => return false,
    };
    let message = match TWData::from_ptr_as_ref(message) {
        Some(d) => d,
        None => return false,
    };
    let envelope = match TWData::from_ptr_as_ref(envelope) {
        Some(d) => d,
        None => return false,
    };
    let context = match TWData::from_ptr_as_ref(context) {
        Some(d) => d,
        None => return false,
    };
    let pk = match SlhPublicKey::from_bytes(public_key.as_slice()) {
        Ok(pk) => pk,
        Err(_) => return false,
    };
    slh_verify_ctx(
        &pk,
        message.as_slice(),
        envelope.as_slice(),
        context.as_slice(),
    )
    .unwrap_or(false)
}
