// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

use crate::message::{
    EthMessage, MessageSigningError, MessageSigningErrorKind, MessageSigningResult,
};
use crate::rlp::list::RlpList;
use crate::transaction::authorization_list::Authorization;
use std::iter;
use std::str::FromStr;
use tw_coin_entry::error::prelude::*;
use tw_hash::sha3::keccak256;
use tw_hash::H256;

pub const EIP_7702_MAGIC_PREFIX: u8 = 0x05;

impl FromStr for Authorization {
    type Err = MessageSigningErrorKind;

    fn from_str(s: &str) -> Result<Self, Self::Err> {
        serde_json::from_str(s).map_err(|_| MessageSigningErrorKind::TypeValueMismatch)
    }
}

impl Authorization {
    /// Refuses chain id 0: under EIP-7702 it makes the authorization valid on every chain, so
    /// anyone could replay the delegation elsewhere. Every path that signs an authorization (or
    /// hands its hash out to be signed) checks this; verifying one that is already signed does not.
    pub fn check_chain_id(&self) -> MessageSigningResult<()> {
        if self.chain_id.is_zero() {
            return MessageSigningError::err(MessageSigningErrorKind::InvalidChainId)
                .context("EIP-7702 authorization chain id must not be 0");
        }
        Ok(())
    }

    /// The hash to sign, see [`Authorization::check_chain_id`].
    pub fn signing_hash(&self) -> MessageSigningResult<H256> {
        self.check_chain_id()?;
        self.hash()
    }
}

impl EthMessage for Authorization {
    fn hash(&self) -> MessageSigningResult<H256> {
        let mut list = RlpList::new();
        list.append(&self.chain_id)
            .append(&self.address)
            .append(&self.nonce);

        let to_hash: Vec<_> = iter::once(EIP_7702_MAGIC_PREFIX)
            .chain(list.finish())
            .collect();

        let hash_data = keccak256(&to_hash);
        Ok(H256::try_from(hash_data.as_slice()).expect("Expected 32-byte hash"))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::address::Address;
    use std::str::FromStr;
    use tw_encoding::hex::ToHex;
    use tw_keypair::ecdsa::secp256k1;
    use tw_keypair::traits::SigningKeyTrait;
    use tw_number::U256;

    #[test]
    fn test_pre_hash() {
        let authorization = Authorization {
            chain_id: U256::from(1_u32),
            address: Address::from_str("0xB91aaa96B138A1B1D94c9df4628187132c5F2bf1").unwrap(),
            nonce: U256::from(1_u32),
        };
        assert_eq!(
            Authorization::hash(&authorization).unwrap().to_hex(),
            "3ae543b2fa103a39a6985d964a67caed05f6b9bb2430ad6d498cda743fe911d9"
        );
    }

    #[test]
    fn test_sign_authorization() {
        let authorization = Authorization {
            chain_id: U256::from(1_u32),
            address: Address::from_str("0xB91aaa96B138A1B1D94c9df4628187132c5F2bf1").unwrap(),
            nonce: U256::from(1_u32),
        };
        let private_key = secp256k1::PrivateKey::try_from(
            "0x947dd69af402e7f48da1b845dfc1df6be593d01a0d8274bd03ec56712e7164e8",
        )
        .unwrap();
        let pre_hash = authorization.hash().unwrap();
        let signature = private_key.sign(pre_hash).unwrap();

        assert_eq!(
            signature.r().to_hex(),
            "2c39f2f64441dd38c364ee175dc6b9a87f34ca330bce968f6c8e22811e3bb710"
        );
        assert_eq!(
            signature.s().to_hex(),
            "5f1bcde93dee4b214e60bc0e63babcc13e4fecb8a23c4098fd89844762aa012c"
        );
        assert_eq!(signature.v(), 1);
    }

    #[test]
    fn test_signing_hash_refuses_chain_id_zero() {
        let authorization = Authorization {
            chain_id: U256::zero(),
            address: Address::from_str("0xB91aaa96B138A1B1D94c9df4628187132c5F2bf1").unwrap(),
            nonce: U256::from(1_u32),
        };
        assert!(matches!(
            authorization.signing_hash().unwrap_err().error_type(),
            MessageSigningErrorKind::InvalidChainId
        ));
        // Hashing alone (as verification does) still works.
        assert!(authorization.hash().is_ok());
    }
}
