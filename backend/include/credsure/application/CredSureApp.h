#ifndef CREDSURE_APPLICATION_CREDSURE_APP_H
#define CREDSURE_APPLICATION_CREDSURE_APP_H

#include <string>
#include <credsure/core/Blockchain.h>
#include <credsure/issuer/TrustedIssuer.h>
#include <credsure/models/Certificate.h>
#include <credsure/storage/CertificateRepository.h>
#include <credsure/verification/VerificationEngine.h>

namespace credsure {
namespace application {

class CredSureApp {
private:
    storage::CertificateRepository repository_;
    core::Blockchain blockchain_;

    void rebuildBlockchainFromStorage();

public:
    CredSureApp();

    std::vector<issuer::TrustedIssuer> listTrustedIssuers() const;
    models::Certificate issueCertificate(
        const std::string& issuerID,
        models::Certificate certificate);
    models::Certificate issueCertificate(models::Certificate certificate);
    verification::VerificationResult verifyCertificate(
        const models::Certificate& uploadedCertificate,
        std::string& reportPath);

    bool findCertificate(const std::string& certID, models::Certificate& certificate) const;
};

} // namespace application
} // namespace credsure

#endif
