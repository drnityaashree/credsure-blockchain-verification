/**
 * @file Blockchain.h
 * @brief The core blockchain controller for CredSure.
 *
 * Manages the chain of blocks, handles mining (Proof-of-Work),
 * and provides forensic validation of the entire ledger.
 *
 * Design Pattern: Singleton-like global ledger (one chain per system).
 * Thread-safety: External synchronization required if accessed from multiple threads.
 */
#ifndef CREDSURE_BLOCKCHAIN_H
#define CREDSURE_BLOCKCHAIN_H

#include <vector>
#include <memory>
#include "Block.h"
#include <credsure/security/HashEngine.h>

namespace credsure {
namespace core {

/**
 * @class Blockchain
 * @brief Manages the immutable ledger of certificates.
 *
 * Core responsibilities:
 *  1. Maintain the canonical chain
 *  2. Mine new blocks with adjustable difficulty
 *  3. Validate chain integrity (forensic check)
 *  4. Retrieve blocks by index or certificate ID
 */
class Blockchain {
private:
    std::vector<std::unique_ptr<Block>> chain_; ///< The chain (unique_ptr for RAII)
    int difficulty_;                             ///< Mining difficulty (leading zero count)

    /**
     * @brief Creates the Genesis block.
     * Genesis is hardcoded with system origin data.
     */
    std::unique_ptr<Block> createGenesisBlock();
    const Block* findBlockByCertificate(const std::string& certID) const;

public:
    /**
     * @brief Initializes the blockchain with a new genesis block.
     * @param difficulty Mining difficulty (default=4 → 4 leading zeros)
     */
    explicit Blockchain(int difficulty = 4);

    ~Blockchain() = default;

    /**
     * @brief Adds a new block containing a batch of certificates.
     * Creates the block, mines it, then appends to chain.
     * @param certificates Vector of certificates to add
     * @throws std::runtime_error if mining fails (should never happen)
     */
    void addBlock(const std::vector<models::Certificate>& certificates);

    /**
     * @brief Mines a block by finding a valid nonce.
     * The block's hash must start with `difficulty_` number of '0' characters.
     * @param block Block to mine (modified in-place with nonce and hash)
     */
    void mineBlock(Block& block) const;

    /**
     * @brief Validates the entire chain's cryptographic integrity.
     * Checks:
     *  1. Each block's hash matches its content (no local tampering)
     *  2. Previous hash pointer linkage (no chain breaks)
     * @return true if chain is valid, false if any inconsistency found
     */
    bool isChainValid() const;

    /**
     * @brief Returns the latest (tip) block of the chain.
     * @return Reference to latest Block
     */
    Block& getLatestBlock();

    /**
     * @brief Returns the full chain (read-only).
     * Used by forensic engine to scan historical records.
     */
    const std::vector<std::unique_ptr<Block>>& getChain() const { return chain_; }

    /**
     * @brief Returns current mining difficulty.
     */
    int getDifficulty() const { return difficulty_; }

    /**
     * @brief Sets mining difficulty (persists for future blocks).
     * @param diff New difficulty (≥ 1)
     */
    void setDifficulty(int diff) { difficulty_ = diff; }

    /**
     * @brief Gets the number of blocks in the chain (including genesis).
     */
    size_t size() const { return chain_.size(); }

    /**
     * @brief Finds a certificate by its ID across all blocks.
     * @param certID Unique certificate identifier
     * @return Pointer to Certificate if found, nullptr otherwise
     */
    const models::Certificate* findCertificate(const std::string& certID) const;
};

} // namespace core
} // namespace credsure

#endif // CREDSURE_BLOCKCHAIN_H
