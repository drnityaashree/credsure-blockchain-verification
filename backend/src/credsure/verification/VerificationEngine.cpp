#include <credsure/verification/VerificationEngine.h>
#include <credsure/security/SignatureEngine.h>

namespace credsure {
namespace verification {

VerificationResult VerificationEngine::verifyCertificate(
    const models::Certificate& uploadedCert,
    const core::Blockchain& blockchain) {
    VerificationResult result;
    result.blockchainValid = blockchain.isChainValid();
    result.forensicReport = detection::TamperEngine::analyze(uploadedCert, blockchain);

    const auto* original = blockchain.findCertificate(uploadedCert.certID);
    if (original != nullptr) {
        result.hashMatched = uploadedCert.pdfHash == original->pdfHash;
        result.signatureValid = security::SignatureEngine::verify(
            uploadedCert.pdfHash, uploadedCert.signature, uploadedCert.publicKey);
    }

    result.authentic = result.blockchainValid &&
                       result.forensicReport.isAuthentic &&
                       result.hashMatched &&
                       result.signatureValid;
    result.decision = result.authentic
        ? "AUTHENTIC: blockchain, hash, signature, and fields match."
        : "TAMPERED: one or more forensic verification checks failed.";
    return result;
}

} // namespace verification
} // namespace credsure
