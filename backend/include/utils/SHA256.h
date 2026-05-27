#ifndef SHA256_H
#define SHA256_H

#include <string>

/**
 * @brief Cryptographic Hashing Utility for CredSure.
 * 
 * This class provides the SHA-256 algorithm implementation needed to 
 * generate document fingerprints and mine blocks.
 */
class SHA256 {
public:
    /**
     * @brief Generates a SHA-256 hash string for the given input.
     * @param input The text to hash.
     * @return A 64-character hexadecimal hash string.
     */
    static std::string hash(const std::string& input);

    /**
     * @brief Reads a file in binary mode and generates its SHA-256 fingerprint.
     * @param filePath Path to the file.
     */
    static std::string hashFile(const std::string& filePath);
};

#endif // SHA256_H
