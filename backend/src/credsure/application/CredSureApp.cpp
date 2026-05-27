#include <credsure/application/CredSureApp.h>
#include <credsure/forensic/ReportWriter.h>
#include <credsure/qr/QRPayload.h>
#include <credsure/security/HashEngine.h>
#include <credsure/security/SignatureEngine.h>
#include <credsure/utils/AuditLogger.h>

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace credsure {
namespace application {

namespace {

std::string fieldHashesFor(const models::Certificate& certificate) {
    return "studentName=" + security::HashEngine::SHA256(certificate.studentName) +
           ";universityName=" + security::HashEngine::SHA256(certificate.universityName) +
           ";issuerID=" + security::HashEngine::SHA256(certificate.issuerID) +
           ";issuerName=" + security::HashEngine::SHA256(certificate.issuerName) +
           ";issuerType=" + security::HashEngine::SHA256(certificate.issuerType) +
           ";degreeType=" + security::HashEngine::SHA256(certificate.degreeType) +
           ";major=" + security::HashEngine::SHA256(certificate.major) +
           ";issueDate=" + security::HashEngine::SHA256(certificate.issueDate) +
           ";gpa=" + security::HashEngine::SHA256(certificate.gpa);
}

std::string nowTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#if defined(_MSC_VER)
    localtime_s(&tm, &t);
#elif defined(__unix__) || defined(__APPLE__)
    localtime_r(&t, &tm);
#else
    tm = *std::localtime(&t);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S");
    return oss.str();
}

} // namespace

CredSureApp::CredSureApp()
    : repository_(), blockchain_(3) {
    rebuildBlockchainFromStorage();
}

void CredSureApp::rebuildBlockchainFromStorage() {
    const auto certificates = repository_.loadAll();
    for (const auto& certificate : certificates) {
        blockchain_.addBlock({certificate});
    }
}

std::vector<issuer::TrustedIssuer> CredSureApp::listTrustedIssuers() const {
    return issuer::IssuerRegistry::trustedIssuers();
}

models::Certificate CredSureApp::issueCertificate(
    const std::string& issuerID,
    models::Certificate certificate) {
    issuer::TrustedIssuer trustedIssuer;
    if (!issuer::IssuerRegistry::findById(issuerID, trustedIssuer) || !trustedIssuer.trusted) {
        throw std::runtime_error("Untrusted issuer cannot register certificates");
    }

    certificate.issuerID = trustedIssuer.issuerID;
    certificate.issuerName = trustedIssuer.issuerName;
    certificate.issuerType = trustedIssuer.issuerType;
    certificate.publicKey = trustedIssuer.publicKey;
    certificate.pdfHash = security::HashEngine::SHA256(certificate.canonicalPayload());
    certificate.fieldHashes = fieldHashesFor(certificate);
    certificate.signature = security::SignatureEngine::sign(certificate.pdfHash, trustedIssuer.privateKey);

    blockchain_.addBlock({certificate});
    repository_.save(certificate);
    qr::QRPayload::writePayloadFile(certificate);

    utils::AuditLogger::setLogDirectory("audit");
    utils::AuditLogger::logEvent({
        nowTimestamp(),
        certificate.certID,
        "ISSUE_CERTIFICATE",
        "ISSUED",
        0.0,
        trustedIssuer.issuerID,
        "Trusted issuer " + trustedIssuer.issuerName + " issued, hashed, signed, mined, and QR payload generated."
    });

    return certificate;
}

models::Certificate CredSureApp::issueCertificate(models::Certificate certificate) {
    const std::string issuerID = certificate.issuerID.empty() ? certificate.universityName : certificate.issuerID;
    return issueCertificate(issuerID, certificate);
}

verification::VerificationResult CredSureApp::verifyCertificate(
    const models::Certificate& uploadedCertificate,
    std::string& reportPath) {
    const auto result = verification::VerificationEngine::verifyCertificate(
        uploadedCertificate, blockchain_);

    reportPath = forensic::ReportWriter::writeTextReport(
        result, uploadedCertificate.certID);

    utils::AuditLogger::setLogDirectory("audit");
    utils::AuditLogger::logEvent({
        result.forensicReport.timestamp,
        uploadedCertificate.certID,
        "VERIFY_CERTIFICATE",
        result.authentic ? "AUTHENTIC" : "TAMPERED",
        result.forensicReport.riskScore,
        "127.0.0.1",
        result.decision
    });

    return result;
}

bool CredSureApp::findCertificate(
    const std::string& certID,
    models::Certificate& certificate) const {
    return repository_.findById(certID, certificate);
}

} // namespace application
} // namespace credsure
