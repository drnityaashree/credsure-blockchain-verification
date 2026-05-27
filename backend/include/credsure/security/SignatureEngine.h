#ifndef CREDSURE_SECURITY_SIGNATURE_ENGINE_H
#define CREDSURE_SECURITY_SIGNATURE_ENGINE_H

#include <string>

namespace credsure {
namespace security {

class SignatureEngine {
public:
    static std::string sign(const std::string& dataHash, const std::string& privateKey);
    static bool verify(const std::string& dataHash, const std::string& signature, const std::string& publicKey);
    static void generateKeyPair(std::string& pubKey, std::string& privKey);

    // Key persistence — critical for cross-session verification
    static bool saveKeyPair(const std::string& pubKey, const std::string& privKey,
                            const std::string& path = "storage/keys/system.keypair");
    static bool loadKeyPair(std::string& pubKey, std::string& privKey,
                            const std::string& path = "storage/keys/system.keypair");
};

} // namespace security
} // namespace credsure

#endif
