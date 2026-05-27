#ifndef CREDSURE_VERIFICATION_ENGINE_H
#define CREDSURE_VERIFICATION_ENGINE_H

#include <string>
#include <credsure/core/Blockchain.h>
#include <credsure/detection/TamperEngine.h>
#include <credsure/models/Certificate.h>

namespace credsure {
namespace verification {

struct VerificationResult {
    bool authentic{false};
    bool blockchainValid{false};
    bool hashMatched{false};
    bool signatureValid{false};
    detection::TamperEngine::Report forensicReport;
    std::string decision;
};

class VerificationEngine {
public:
    static VerificationResult verifyCertificate(
        const models::Certificate& uploadedCert,
        const core::Blockchain& blockchain);
};

} // namespace verification
} // namespace credsure

#endif
