#ifndef CREDSURE_CORE_BLOCK_H
#define CREDSURE_CORE_BLOCK_H

#include <string>
#include <vector>
#include <ctime>
#include <credsure/models/Certificate.h>

namespace credsure { namespace core {

class Block {
private:
    int index_;
    std::time_t timestamp_;
    int nonce_;
    std::string previousHash_;
    std::string hash_;
    std::vector<models::Certificate> certificates_;

    std::string calculateHashInput() const {
        std::string input = std::to_string(index_) + "|" +
            std::to_string(timestamp_) + "|" + previousHash_ + "|" +
            std::to_string(nonce_) + "|";
        for (const auto& c : certificates_) input += c.toString() + ";";
        return input;
    }

public:
    Block(int index, const std::vector<models::Certificate>& certificates);

    int getIndex() const noexcept { return index_; }
    std::time_t getTimestamp() const noexcept { return timestamp_; }
    int getNonce() const noexcept { return nonce_; }
    const std::string& getPreviousHash() const noexcept { return previousHash_; }
    const std::string& getHash() const noexcept { return hash_; }
    const std::vector<models::Certificate>& getCertificates() const noexcept { return certificates_; }
    std::string calculateHash() const;

    void setPreviousHash(const std::string& h) { previousHash_ = h; }
    void setNonce(int n) { nonce_ = n; }
    void setHash(const std::string& h) { hash_ = h; }
};

}} // namespace credsure::core

#endif
