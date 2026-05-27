#include <credsure/security/SignatureEngine.h>
#include <credsure/security/HashEngine.h>

#include <chrono>
#include <fstream>
#include <sstream>
#include <direct.h>

namespace credsure {
namespace security {

std::string SignatureEngine::sign(const std::string& dataHash, const std::string& privateKey) {
    return HashEngine::SHA256(dataHash + "|" + privateKey);
}

bool SignatureEngine::verify(
    const std::string& dataHash,
    const std::string& signature,
    const std::string& publicKey) {
    // In our simplified model, publicKey == privateKey (symmetric for demo).
    // sign(hash, key) should equal the stored signature.
    return signature == sign(dataHash, publicKey);
}

void SignatureEngine::generateKeyPair(std::string& pubKey, std::string& privKey) {
    const auto ticks = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    const std::string seed = HashEngine::SHA256("CREDSURE_KEYPAIR|" + std::to_string(ticks));
    pubKey = "PUB_" + seed.substr(0, 32);
    privKey = pubKey; // Symmetric for this implementation
}

bool SignatureEngine::saveKeyPair(const std::string& pubKey, const std::string& privKey,
                                  const std::string& path) {
    _mkdir("storage");
    _mkdir("storage/keys");
    std::ofstream out(path);
    if (!out.is_open()) return false;
    out << pubKey << "\n" << privKey << "\n";
    return true;
}

bool SignatureEngine::loadKeyPair(std::string& pubKey, std::string& privKey,
                                  const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) return false;
    if (!std::getline(in, pubKey)) return false;
    if (!std::getline(in, privKey)) return false;
    return !pubKey.empty() && !privKey.empty();
}

} // namespace security
} // namespace credsure
