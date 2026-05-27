#include <credsure/core/Blockchain.h>
#include <credsure/security/HashEngine.h>
#include <iostream>
#include <stdexcept>

namespace credsure { namespace core {

std::unique_ptr<Block> Blockchain::createGenesisBlock() {
    std::vector<models::Certificate> certs;
    models::Certificate g;
    g.certID = "GENESIS-0000";
    g.studentName = "SYSTEM";
    g.universityName = "CREDSURE ORIGIN";
    g.degreeType = "GENESIS";
    g.major = "SYSTEM";
    g.issueDate = "1970-01-01";
    g.gpa = "0.0";
    certs.push_back(g);

    auto block = std::make_unique<Block>(0, certs);
    block->setPreviousHash(std::string(64, '0'));
    mineBlock(*block);
    return block;
}

Blockchain::Blockchain(int difficulty) : difficulty_(difficulty) {
    if (difficulty_ < 1) throw std::invalid_argument("Difficulty >= 1 required");
    chain_.push_back(createGenesisBlock());
}

void Blockchain::addBlock(const std::vector<models::Certificate>& certs) {
    if (certs.empty()) throw std::invalid_argument("Cannot add empty block");
    auto block = std::make_unique<Block>(static_cast<int>(chain_.size()), certs);
    block->setPreviousHash(getLatestBlock().getHash());
    mineBlock(*block);
    chain_.push_back(std::move(block));
}

void Blockchain::mineBlock(Block& block) const {
    std::string target(difficulty_, '0');
    int attempts = 0;
    while (true) {
        if (++attempts > 100000000) throw std::runtime_error("Mining aborted");
        std::string h = block.calculateHash();
        if (h.substr(0, difficulty_) == target) {
            block.setHash(h);
            return;
        }
        block.setNonce(block.getNonce() + 1);
    }
}

bool Blockchain::isChainValid() const {
    for (size_t i = 1; i < chain_.size(); ++i) {
        const Block& cur = *chain_[i];
        const Block& prev = *chain_[i - 1];
        std::string h = cur.calculateHash();
        if (cur.getHash() != h) {
            std::cerr << "[SECURITY] Block " << i << " hash mismatch!\n";
            return false;
        }
        if (cur.getPreviousHash() != prev.getHash()) {
            std::cerr << "[SECURITY] Block " << i << " chain broken!\n";
            return false;
        }
    }
    return true;
}

Block& Blockchain::getLatestBlock() {
    return *chain_.back();
}

const Block* Blockchain::findBlockByCertificate(const std::string& cid) const {
    for (const auto& b : chain_) {
        for (const auto& c : b->getCertificates()) {
            if (c.certID == cid) {
                return b.get();
            }
        }
    }
    return nullptr;
}

const models::Certificate* Blockchain::findCertificate(const std::string& cid) const {
    for (auto blockIt = chain_.rbegin(); blockIt != chain_.rend(); ++blockIt)
        for (const auto& c : (*blockIt)->getCertificates())
            if (c.certID == cid) return &c;
    return nullptr;
}

}} // namespace credsure::core
