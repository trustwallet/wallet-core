// SPDX-License-Identifier: Apache-2.0

//! The Quantova QCore account, one post quantum identity across every asset in the wallet.
//!
//! One seed derives the whole account, the hybrid signer and the encapsulation key. It gives a Q1
//! address, hybrid signatures, and a self backup that seals any asset's key under its own key. The
//! same seed restores all of it.

use crate::kem::{HybridKem, HybridKemPublicKey};
use crate::seal::{open, seal_with_entropy};
use crate::{verify, verify_with_context, Error, HybridAccount, HybridPublicKey};

/// A complete Quantova post quantum account for one wallet index.
pub struct QCoreAccount {
    signer: HybridAccount,
    kem: HybridKem,
}

impl QCoreAccount {
    /// Derive the whole account from the wallet seed. The signer and the encapsulation key come from
    /// separate domain separated paths of the one seed, so one recovery phrase restores both.
    pub fn from_seed(master_seed: &[u8], index: u32) -> Result<Self, Error> {
        Ok(Self {
            signer: HybridAccount::from_seed(master_seed, index)?,
            kem: HybridKem::from_seed(master_seed, index)?,
        })
    }

    /// The account's Quantova Q1 address, its post quantum identity.
    pub fn q1_address(&self) -> String {
        self.signer.public_key().q1_address()
    }

    /// The hybrid public key a verifier checks signatures against.
    pub fn public_key(&self) -> HybridPublicKey {
        self.signer.public_key()
    }

    /// The encapsulation public key other parties seal data to for this account.
    pub fn encryption_public_key(&self) -> HybridKemPublicKey {
        self.kem.public_key()
    }

    /// Sign a message with caller entropy, producing the hybrid envelope.
    pub fn sign_with_entropy(&self, entropy: &[u8], message: &[u8]) -> Result<Vec<u8>, Error> {
        self.signer.sign_with_entropy(entropy, message)
    }

    /// Sign with caller entropy under a caller chosen context, for binding to a chain id or a purpose.
    pub fn sign_with_entropy_context(
        &self,
        entropy: &[u8],
        message: &[u8],
        context: &[u8],
    ) -> Result<Vec<u8>, Error> {
        self.signer
            .sign_with_entropy_context(entropy, message, context)
    }

    /// Verify a hybrid signature for this account.
    pub fn verify(&self, message: &[u8], envelope: &[u8]) -> Result<bool, Error> {
        verify(&self.signer.public_key(), message, envelope)
    }

    /// Verify under a caller chosen context.
    pub fn verify_with_context(
        &self,
        message: &[u8],
        envelope: &[u8],
        context: &[u8],
    ) -> Result<bool, Error> {
        verify_with_context(&self.signer.public_key(), message, envelope, context)
    }

    /// Seal any asset's key material under this account's own encapsulation key. A wallet seals every
    /// chain's stored secret this way to make its whole backup quantum secure. Only this account opens it.
    pub fn seal_backup(&self, material: &[u8], entropy: &[u8]) -> Result<Vec<u8>, Error> {
        seal_with_entropy(&self.kem.public_key(), material, entropy)
    }

    /// Open a backup sealed to this account.
    pub fn open_backup(&self, sealed: &[u8]) -> Result<Vec<u8>, Error> {
        open(&self.kem, sealed)
    }
}
