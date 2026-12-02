// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include "TransactionMessage.h"

#include <algorithm>
#include <cstdint>

namespace TW::Solana {

// Domain separation for Solana message signing — a line-for-line port of the App's rule
// (SC-140951: mobile-monorepo `solana-transaction-message.ts`, from Kotlin `SolanaTransactionMessage.kt`),
// so signing a message with a StoredKey refuses exactly the messages the App refuses.
//
// A validator verifies a transaction signature as ed25519 over the serialized transaction message,
// and message bytes are signed raw — so a "message" that is exactly a transaction message would yield
// a broadcastable transaction signature. Such bytes are recognised as a complete legacy or v0 message
// that satisfies the header / index rules a validator enforces and uses up every byte. Padding or
// truncating the bytes defeats the attack, so those are not transaction messages; off-chain messages
// (0xff prefix) and other versions never match. Pure byte parsing; no key involved.
namespace {

class SolanaMessageReader {
public:
    explicit SolanaMessageReader(const Data& bytes) : bytes(bytes) {}

    bool isExhausted() const { return offset == bytes.size(); }

    // Each read returns false when out of bytes (the TS reader throws; any throw means "not a transaction").
    bool u8(uint32_t& out) {
        if (offset >= bytes.size()) {
            return false;
        }
        out = bytes[offset++];
        return true;
    }

    bool skip(uint64_t count) {
        if (count > bytes.size() - offset) {
            return false;
        }
        offset += static_cast<size_t>(count);
        return true;
    }

    // Solana `short_vec` length: 7 bits per byte, at most 3 bytes.
    bool compactU16(uint32_t& out) {
        uint32_t value = 0;
        for (int i = 0; i < 3; i++) {
            uint32_t byte = 0;
            if (!u8(byte)) {
                return false;
            }
            value |= (byte & 0x7f) << (7 * i);
            if ((byte & 0x80) == 0) {
                out = value;
                return true;
            }
        }
        return false; // compact-u16 too long
    }

private:
    const Data& bytes;
    size_t offset = 0;
};

constexpr uint32_t gSolanaVersionPrefix = 0x80;
constexpr uint64_t gSolanaPublicKeyLength = 32;
constexpr uint64_t gSolanaBlockhashLength = 32;

struct SolanaMessageHeader {
    bool versioned = false;
    uint32_t numRequiredSignatures = 0;
    uint32_t numReadonlySigned = 0;
    uint32_t numReadonlyUnsigned = 0;
    uint32_t numStaticKeys = 0;
};

// Version prefix (legacy, or 0x80 for v0), header, static account keys and recent blockhash.
bool readSolanaHeader(SolanaMessageReader& reader, SolanaMessageHeader& header) {
    uint32_t first = 0;
    if (!reader.u8(first)) {
        return false;
    }
    header.versioned = (first & gSolanaVersionPrefix) != 0;
    // Only v0 exists; 0xff (the off-chain message prefix) is not a version.
    if (header.versioned && (first != gSolanaVersionPrefix || !reader.u8(first))) {
        return false;
    }
    header.numRequiredSignatures = first;
    return reader.u8(header.numReadonlySigned) && reader.u8(header.numReadonlyUnsigned) &&
           reader.compactU16(header.numStaticKeys) &&
           reader.skip(header.numStaticKeys * gSolanaPublicKeyLength) && reader.skip(gSolanaBlockhashLength);
}

// One compiled instruction: program index, account indexes, data. Tracks the highest indexes seen.
bool readSolanaInstruction(SolanaMessageReader& reader, int64_t& maxProgramIndex, int64_t& maxAccountIndex) {
    uint32_t programIndex = 0;
    uint32_t numAccounts = 0;
    if (!reader.u8(programIndex) || !reader.compactU16(numAccounts)) {
        return false;
    }
    maxProgramIndex = std::max<int64_t>(maxProgramIndex, programIndex);
    for (uint32_t j = numAccounts; j > 0; j--) {
        uint32_t accountIndex = 0;
        if (!reader.u8(accountIndex)) {
            return false;
        }
        maxAccountIndex = std::max<int64_t>(maxAccountIndex, accountIndex);
    }
    uint32_t dataLength = 0;
    return reader.compactU16(dataLength) && reader.skip(dataLength);
}

bool readSolanaInstructions(SolanaMessageReader& reader, int64_t& maxProgramIndex, int64_t& maxAccountIndex) {
    uint32_t numInstructions = 0;
    if (!reader.compactU16(numInstructions)) {
        return false;
    }
    for (uint32_t i = numInstructions; i > 0; i--) {
        if (!readSolanaInstruction(reader, maxProgramIndex, maxAccountIndex)) {
            return false;
        }
    }
    return true;
}

// One address-lookup table: its key, then the writable and the readonly indexes it adds.
bool readSolanaLookupTable(SolanaMessageReader& reader, uint64_t& numLookupKeys) {
    if (!reader.skip(gSolanaPublicKeyLength)) {
        return false;
    }
    for (int k = 0; k < 2; k++) {
        uint32_t count = 0;
        if (!reader.compactU16(count) || !reader.skip(count)) {
            return false;
        }
        numLookupKeys += count;
    }
    return true;
}

bool readSolanaLookupTables(SolanaMessageReader& reader, uint64_t& numLookupKeys) {
    uint32_t numLookups = 0;
    if (!reader.compactU16(numLookups)) {
        return false;
    }
    for (uint32_t i = numLookups; i > 0; i--) {
        if (!readSolanaLookupTable(reader, numLookupKeys)) {
            return false;
        }
    }
    return true;
}

bool solanaMessageParses(SolanaMessageReader& reader) {
    SolanaMessageHeader header;
    int64_t maxProgramIndex = -1;
    int64_t maxAccountIndex = -1;
    uint64_t numLookupKeys = 0;
    if (!readSolanaHeader(reader, header) ||
        !readSolanaInstructions(reader, maxProgramIndex, maxAccountIndex) ||
        (header.versioned && !readSolanaLookupTables(reader, numLookupKeys))) {
        return false;
    }

    const uint64_t numKeys = header.numStaticKeys + numLookupKeys;
    return reader.isExhausted() &&
           header.numReadonlySigned < header.numRequiredSignatures &&
           static_cast<uint64_t>(header.numRequiredSignatures) + header.numReadonlyUnsigned <= header.numStaticKeys &&
           maxProgramIndex < static_cast<int64_t>(header.numStaticKeys) &&
           maxAccountIndex < static_cast<int64_t>(numKeys);
}

} // namespace

bool isTransactionMessage(const Data& message) {
    SolanaMessageReader reader(message);
    return solanaMessageParses(reader);
}

} // namespace TW::Solana
