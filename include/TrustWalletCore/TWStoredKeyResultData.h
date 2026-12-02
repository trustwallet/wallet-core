// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#pragma once

#include "TWBase.h"
#include "TWData.h"
#include "TWStoredKeyError.h"
#include "TWString.h"

TW_EXTERN_C_BEGIN

/// Result of an operation that uses the key of a StoredKey account: either data or a \TWStoredKeyError.
TW_EXPORT_CLASS
struct TWStoredKeyResultData;

/// Deletes a result.
///
/// \param result Non-null pointer to a result
TW_EXPORT_METHOD
void TWStoredKeyResultDataDelete(struct TWStoredKeyResultData* _Nonnull result);

/// The outcome of the operation; \TWStoredKeyErrorOk when it succeeded.
///
/// \param result Non-null pointer to a result
/// \return The error code
TW_EXPORT_PROPERTY
enum TWStoredKeyError TWStoredKeyResultDataError(const struct TWStoredKeyResultData* _Nonnull result);

/// The output (its format is documented on each function), or null on failure.
///
/// \param result Non-null pointer to a result
/// \note Returned object needs to be deleted with \TWDataDelete
/// \return The output if the operation succeeded, null otherwise
TW_EXPORT_PROPERTY
TWData* _Nullable TWStoredKeyResultDataData(const struct TWStoredKeyResultData* _Nonnull result);

/// A fixed description of the failure, for diagnostics; empty on success. It never contains the input,
/// an address, a password or key material.
///
/// \param result Non-null pointer to a result
/// \note Returned object needs to be deleted with \TWStringDelete
/// \return The description
TW_EXPORT_PROPERTY
TWString* _Nonnull TWStoredKeyResultDataErrorMessage(const struct TWStoredKeyResultData* _Nonnull result);

TW_EXTERN_C_END
