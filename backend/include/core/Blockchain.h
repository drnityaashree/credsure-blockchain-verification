#ifndef BLOCKCHAIN_H
#define BLOCKCHAIN_H

#include <vector>
#include "../models/Block.h"

/**
 * @brief The Core Blockchain Controller for CredSure.
 * 
 * Manages the list of blocks, handles Proof of Work (Mining), 
 * and provides forensic validation of the entire ledger.
 */
class Blockchain {
private:
    std::vector<Block> chain;   // The immutable ledger
    int difficulty;             // Mining difficulty (e.g., number of leading zeros)

    /**
     * @brief Creates the very first block in the chain (The Genesis Block).
     */
    Block createGenesisBlock();

public:
    /**
     * @brief Initializes the blockchain with a Genesis Block.
     * @param diff The mining difficulty (default 4).
     */
    Blockchain(int diff = 4);

    /**
     * @brief Adds a new block containing a batch of certificates.
     * @param certs The certificates to be added.
     */
    void addBlock(std::vector<Certificate> certs);

    /**
     * @brief The core Mining function (Proof of Work).
     * @param block The block to mine.
     */
    void mineBlock(Block& block);

    /**
     * @brief Forensic check: Validates the integrity of the entire chain.
     * @return true if the chain is valid and untampered, false otherwise.
     */
    bool isChainValid();

    /**
     * @brief Returns the last block in the chain.
     */
    Block getLatestBlock() const;

    /**
     * @brief Access the full chain (for visualization/serialization).
     */
    const std::vector<Block>& getChain() const { return chain; }
};

#endif // BLOCKCHAIN_H
