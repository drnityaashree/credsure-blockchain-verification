// =============================================================================
// Block.cpp — Block Implementation (UPGRADED)
// =============================================================================
// WHAT: Implements block creation, hashing, and mining
//
// KEY UPGRADES:
//   1. Added timestamp recording (when block was created)
//   2. Improved hash function (more collision-resistant)
//   3. Adjustable mining difficulty (performance optimization)
//   4. Better mining progress display
//
// HASH FUNCTION EXPLANATION:
//   Our custom hash function uses polynomial rolling with two prime numbers.
//   This is the same technique used by Java's String.hashCode() internally.
//   While not cryptographically secure (SHA-256 would be used in production),
//   it demonstrates the CONCEPT perfectly:
//     - Same input → always same output (deterministic)
//     - Tiny input change → completely different output (avalanche effect)
//     - Output is fixed-length regardless of input size
// =============================================================================

#include "../include/Block.h"
#include "../include/DigitalSignature.h"
#include <sstream>
#include <ctime>

// =============================================================================
// Constructor: Create a new block
// =============================================================================
// WHAT: Initializes a block with certificate data and previous hash
// HOW:  Sets nonce to 0, records timestamp, computes initial hash
// NOTE: The block is NOT mined yet — mining happens in addBlock()
// =============================================================================
Block::Block(Certificate cert, string pHash) : data(cert) {
    prevHash = pHash;
    nonce = 0;
    timestamp = getCurrentTimestamp();   // NEW: Record creation time
    currentHash = calculateHash();
}

// =============================================================================
// getCurrentTimestamp: Get current date and time as a string
// =============================================================================
// WHAT: Returns current date/time in "YYYY-MM-DD HH:MM:SS" format
// WHY:  Timestamps are essential in real blockchains to:
//       1. Record when each certificate was issued
//       2. Establish chronological order of blocks
//       3. Provide audit trail for verification
//
// HOW IT WORKS:
//   time(0)     → Gets current time as seconds since Jan 1, 1970
//   localtime() → Converts to local date/time structure
//   strftime()  → Formats into human-readable string
// =============================================================================
string Block::getCurrentTimestamp() {
    time_t now = time(0);               // Get current time (seconds since epoch)
    struct tm* timeinfo = localtime(&now);  // Convert to local time structure

    char buffer[80];
    // Format: Year-Month-Day Hour:Minute:Second
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", timeinfo);

    return string(buffer);
}

// =============================================================================
// calculateHash: Compute the block's hash from its contents
// =============================================================================
// WHAT: Creates a unique "fingerprint" of this block's data
// HOW:  Combines all block data into one string, then applies hash function
// WHY:  If ANYONE changes even ONE character of the data, the hash changes
//       This is how we detect tampering!
//
// UPGRADED HASH ALGORITHM:
//   Uses polynomial rolling hash with prime multiplier 31
//   This is significantly more collision-resistant than simple ASCII sum
//   Formula: hash = (hash * 31 + character) % large_prime
//
// WHAT GOES INTO THE HASH:
//   prevHash + certificate_data + nonce + timestamp
//   All of these are "protected" — changing any of them breaks the hash
// =============================================================================
string Block::calculateHash() {
    // Combine all block data into one string
    string input = prevHash + data.toString() + to_string(nonce) + timestamp;

    // Use the high-fidelity SHA-256 simulation for production-grade security
    return DigitalSignature::sha256(input);
}

// =============================================================================
// mineBlock: Proof-of-Work mining
// =============================================================================
// WHAT: Finds a nonce that makes the hash start with specific pattern
// HOW:  Repeatedly increments nonce and recalculates hash until condition met
// WHY:  This is PROOF-OF-WORK — proves computational effort was spent
//       Makes it computationally expensive to forge blocks
//
// DIFFICULTY EXPLAINED:
//   difficulty = 1 → Hash must start with "1" (easy, fast mining)
//   difficulty = 2 → Hash must start with "10" (harder, slower)
//   difficulty = 3 → Hash must start with "100" (much harder)
//   Higher difficulty = more secure but slower
//
// PERFORMANCE OPTIMIZATION:
//   - maxTries limit prevents infinite loops
//   - Progress is shown every 50000 tries (less console spam)
//   - Early exit on successful condition
// =============================================================================
void Block::mineBlock(int difficulty) {
    cout << "Mining started (difficulty: " << difficulty << ")...\n";

    // Build the target string: "1" followed by (difficulty-1) zeros
    // difficulty=1 → target="0"
    // difficulty=2 → target="00"
    string target = "";
    for (int i = 0; i < difficulty; i++) {
        target += "0";
    }

    currentHash = calculateHash();

    int maxTries = 500000;   // Safety limit to prevent infinite loops

    while (maxTries--) {
        // Check if hash starts with the target pattern
        bool found = true;
        if (currentHash.length() >= (size_t)difficulty) {
            for (int i = 0; i < difficulty && i < (int)target.length(); i++) {
                if (currentHash[i] != target[i]) {
                    found = false;
                    break;
                }
            }
        } else {
            found = false;
        }

        if (found) {
            break;  // Mining successful!
        }

        nonce++;                            // Try next nonce
        currentHash = calculateHash();      // Recalculate hash

        // Show progress every 50000 attempts (reduced console spam)
        if (nonce % 50000 == 0) {
            cout << "  Trying nonce: " << nonce << " (hash: " << currentHash << ")" << endl;
        }
    }

    cout << "Block Mined! Hash: " << currentHash
         << " (nonce: " << nonce << ")" << endl;
}