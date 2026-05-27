#ifndef QR_GENERATOR_H
#define QR_GENERATOR_H

#include <string>

/**
 * @brief Bridge between C++ and Python for QR Operations.
 */
class QRGenerator {
public:
    /**
     * @brief Triggers the Python script to generate a QR code.
     * @param certID The ID to embed in the QR.
     * @param txHash The transaction hash to embed.
     */
    static bool generate(const std::string& certID, const std::string& txHash);
};

#endif // QR_GENERATOR_H
