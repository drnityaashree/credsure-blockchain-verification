#ifndef BLOCK_H
#define BLOCK_H

#include <string>
#include <vector>
#include <ctime>
#include "Certificate.h"

/**
 * @brief Represents a single Block in the CredSure Blockchain.
 * 
 * Each block stores a list of Certificates and is cryptographically 
 * linked to its predecessor.
 */
class Block {
public:
    // Metadata
    int index;                  // Position in the chain
    long long timestamp;        // Time of creation
    int nonce;                  // Random number used for Mining (Proof of Work)
    
    // Data
    std::vector<Certificate> certificates; // The actual certificate records
    
    // Cryptographic Hashes
    std::string previousHash;   // Hash of the block before this one
    std::string hash;           // Unique hash of THIS block

    /**
     * @brief Constructor for a new Block
     * @param idx The index of the block
     * @param certs The certificates to be stored
     */
    Block(int idx, const std::vector<Certificate>& certs) 
        : index(idx), certificates(certs), nonce(0) {
        timestamp = std::time(nullptr);
    }

    /**
     * @brief Combines all block data into a single string for hashing.
     * This is the "input" for the SHA-256 algorithm.
     */
    std::string calculateHashInput() const {
        std::string s = std::to_string(index) + std::to_string(timestamp) + previousHash + std::to_string(nonce);
        for (const auto& cert : certificates) {
            s += cert.toString();
        }
        return s;
    }
};

#endif // BLOCK_H
