#ifndef TAMPER_ENGINE_H
#define TAMPER_ENGINE_H

#include <string>
#include <vector>
#include "../models/Certificate.h"
#include "../core/Blockchain.h"

/**
 * @brief The Forensic Analysis Engine for CredSure.
 * 
 * Compares verified records from the blockchain with user-uploaded 
 * documents to detect and localize tampering.
 */
class TamperEngine {
public:
    /**
     * @brief Detailed report of a forensic analysis.
     */
    struct ForensicReport {
        bool isAuthentic;
        double riskScore;
        std::vector<std::string> tamperedFields;
        std::string timestamp;
        std::string originalValue;
        std::string modifiedValue;
    };

    /**
     * @brief Performs a forensic comparison between a certificate and the blockchain.
     * @param uploadedCert The certificate data extracted from the uploaded PDF.
     * @param chain The blockchain to verify against.
     */
    static ForensicReport analyze(const Certificate& uploadedCert, const Blockchain& chain);

private:
    /**
     * @brief Internal helper to calculate risk based on modification severity.
     */
    static double calculateRisk(const std::vector<std::string>& deviations);
};

#endif // TAMPER_ENGINE_H
