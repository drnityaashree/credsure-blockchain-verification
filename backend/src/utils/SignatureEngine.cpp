#include "../../include/utils/SignatureEngine.h"
#include "../../include/utils/SHA256.h"
#include <iostream>

std::string SignatureEngine::sign(const std::string& dataHash, const std::string& privateKey) {
    // In a real RSA implementation, we would use privateKey to encrypt the hash.
    // For this engine, we use an HMAC-style deterministic signature.
    return SHA256::hash(dataHash + privateKey);
}

bool SignatureEngine::verify(const std::string& dataHash, const std::string& signature, const std::string& publicKey) {
    // Verification: We reconstruct the signature using the Public Key and check if it matches.
    // Note: In real RSA, decryption with public key yields the hash.
    std::string expectedSignature = SHA256::hash(dataHash + publicKey);
    return signature == expectedSignature;
}

void SignatureEngine::generateKeys(std::string& pub, std::string& priv) {
    // Simulated Key Pair Generation
    // In production, these would be RSA-2048 or ECC-256 keys.
    pub = "PUB_BNMIT_2024_KEY";
    priv = "PUB_BNMIT_2024_KEY"; // Symmetric for this phase's demonstration
}
