#include "../../include/core/Blockchain.h"
#include "../../include/utils/SHA256.h"
#include <iostream>

Blockchain::Blockchain(int diff) {
    difficulty = diff;
    // Every blockchain starts with a "Genesis Block"
    chain.push_back(createGenesisBlock());
}

Block Blockchain::createGenesisBlock() {
    std::vector<Certificate> genesisCerts;
    Certificate genesis;
    genesis.studentName = "SYSTEM";
    genesis.universityName = "CREDSURE ORIGIN";
    genesis.degreeType = "GENESIS";
    genesisCerts.push_back(genesis);

    Block genesisBlock(0, genesisCerts);
    genesisBlock.previousHash = "0000000000000000000000000000000000000000000000000000000000000000";
    mineBlock(genesisBlock);
    return genesisBlock;
}

Block Blockchain::getLatestBlock() const {
    return chain.back();
}

void Blockchain::addBlock(std::vector<Certificate> certs) {
    Block newBlock(chain.size(), certs);
    newBlock.previousHash = getLatestBlock().hash;
    
    std::cout << "--- Mining Block " << newBlock.index << " ---" << std::endl;
    mineBlock(newBlock);
    
    chain.push_back(newBlock);
    std::cout << "Block Added: " << newBlock.hash << std::endl;
}

void Blockchain::mineBlock(Block& block) {
    // Create a target string of leading zeros based on difficulty
    std::string target(difficulty, '0');
    
    // Proof of Work Loop
    // We keep changing the 'nonce' until the hash starts with our target zeros
    do {
        block.nonce++;
        block.hash = SHA256::hash(block.calculateHashInput());
    } while (block.hash.substr(0, difficulty) != target);
    
    std::cout << "Block Mined! Hash: " << block.hash << std::endl;
}

bool Blockchain::isChainValid() {
    for (size_t i = 1; i < chain.size(); i++) {
        Block currentBlock = chain[i];
        Block previousBlock = chain[i - 1];

        // 1. Check if the block's own hash is still valid
        if (currentBlock.hash != SHA256::hash(currentBlock.calculateHashInput())) {
            std::cout << "SECURITY ALERT: Block " << i << " hash mismatch!" << std::endl;
            return false;
        }

        // 2. Check if the block correctly points to the previous block
        if (currentBlock.previousHash != previousBlock.hash) {
            std::cout << "SECURITY ALERT: Block " << i << " chain broken!" << std::endl;
            return false;
        }
    }
    return true;
}
