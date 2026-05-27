#include <credsure/core/Block.h>
#include <credsure/security/HashEngine.h>

namespace credsure { namespace core {

Block::Block(int index, const std::vector<models::Certificate>& certificates)
    : index_(index), timestamp_(std::time(nullptr)), nonce_(0),
      previousHash_(), hash_(), certificates_(certificates) {}

std::string Block::calculateHash() const {
    return security::HashEngine::SHA256(calculateHashInput());
}

}} // namespace credsure::core
