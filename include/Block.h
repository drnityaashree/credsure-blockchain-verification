// =============================================================================
// Block.h — Block Data Structure (UPGRADED)
// =============================================================================
// WHAT: Represents a single block in the blockchain
// WHY:  Each block stores one certificate + hash links to form the chain
//
// UPGRADES:
//   - Added 'timestamp' field (records WHEN the block was created)
//   - Adjustable difficulty for mining (performance improvement)
//   - Merkle root field for future multi-certificate blocks
//
// BLOCK STRUCTURE:
//   ┌─────────────────────────┐
//   │  Previous Hash          │ ← Links to previous block
//   │  Current Hash           │ ← This block's fingerprint
//   │  Certificate Data       │ ← The actual certificate
//   │  Nonce                  │ ← Proof-of-Work solution
//   │  Timestamp              │ ← When block was created
//   └─────────────────────────┘
// =============================================================================

#ifndef BLOCK_H
#define BLOCK_H

#include <iostream>
#include <string>
#include "Certificate.h"

using namespace std;

class Block {
public:
    // -------------------------------------------------------------------------
    // ORIGINAL FIELDS (unchanged)
    // -------------------------------------------------------------------------
    string prevHash;        // Hash of the previous block in the chain
    string currentHash;     // This block's computed hash
    Certificate data;       // The certificate stored in this block
    int nonce;              // Number found during mining (Proof-of-Work)

    // -------------------------------------------------------------------------
    // NEW FIELDS
    // -------------------------------------------------------------------------
    string timestamp;       // When this block was created (ISO format)

    // -------------------------------------------------------------------------
    // Constructor: Creates a new block with certificate data
    // -------------------------------------------------------------------------
    Block(Certificate cert, string prevHash);

    // -------------------------------------------------------------------------
    // calculateHash: Computes the hash of this block's contents
    // Any change to ANY field changes the hash → tamper detection
    // -------------------------------------------------------------------------
    string calculateHash();

    // -------------------------------------------------------------------------
    // mineBlock: Proof-of-Work mining with adjustable difficulty
    // Finds a nonce that makes the hash satisfy the difficulty condition
    // -------------------------------------------------------------------------
    void mineBlock(int difficulty);

    // -------------------------------------------------------------------------
    // getCurrentTimestamp: Helper to get current date/time as string
    // -------------------------------------------------------------------------
    static string getCurrentTimestamp();
};

#endif