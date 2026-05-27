#ifndef SIGNATURE_ENGINE_H
#define SIGNATURE_ENGINE_H

#include <string>

/**
 * @brief Handles Digital Signatures for CredSure.
 * 
 * Implements a mock RSA signing and verification process to ensure 
 * that only authorized universities can issue certificates.
 */
class SignatureEngine {
public:
    /**
     * @brief Generates a digital signature for a certificate hash.
     * @param dataHash The SHA-256 hash of the certificate.
     * @param privateKey The secret key of the university.
     */
    static std::string sign(const std::string& dataHash, const std::string& privateKey);

    /**
     * @brief Verifies if a signature is valid.
     * @param dataHash The SHA-256 hash of the certificate.
     * @param signature The signature to verify.
     * @param publicKey The public key of the issuing university.
     */
    static bool verify(const std::string& dataHash, const std::string& signature, const std::string& publicKey);

    /**
     * @brief Simple key generator (Simulated for this phase).
     */
    static void generateKeys(std::string& pub, std::string& priv);
};

#endif // SIGNATURE_ENGINE_H
