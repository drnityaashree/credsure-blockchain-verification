#include <credsure/detection/TamperEngine.h>

#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace credsure {
namespace detection {

namespace {

std::string nowIso8601() {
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

void compareField(TamperEngine::Report& report,
                  const std::string& fieldName,
                  const std::string& originalValue,
                  const std::string& modifiedValue) {
    if (originalValue == modifiedValue) {
        return;
    }

    report.tamperedFields.push_back(fieldName);
    report.fieldDifferences.push_back({fieldName, originalValue, modifiedValue});
    if (report.originalValue.empty()) {
        report.originalValue = originalValue;
        report.modifiedValue = modifiedValue;
    }
}

} // namespace

TamperEngine::Report TamperEngine::analyze(
    const models::Certificate& uploadedCert,
    const core::Blockchain& blockchain) {
    Report report;
    report.timestamp = nowIso8601();

    const models::Certificate* original = blockchain.findCertificate(uploadedCert.certID);
    if (original == nullptr) {
        report.riskScore = 100.0;
        report.tamperedFields.push_back("Certificate ID");
        report.fieldDifferences.push_back(
            {"Certificate ID", "Not found in blockchain", uploadedCert.certID});
        report.summary = "Certificate ID does not exist in the immutable ledger.";
        return report;
    }

    compareField(report, "Student Name", original->studentName, uploadedCert.studentName);
    compareField(report, "University Name", original->universityName, uploadedCert.universityName);
    compareField(report, "Issuer ID", original->issuerID, uploadedCert.issuerID);
    compareField(report, "Issuer Name", original->issuerName, uploadedCert.issuerName);
    compareField(report, "Issuer Type", original->issuerType, uploadedCert.issuerType);
    compareField(report, "Degree Type", original->degreeType, uploadedCert.degreeType);
    compareField(report, "Major / Branch", original->major, uploadedCert.major);
    compareField(report, "Issue Date", original->issueDate, uploadedCert.issueDate);
    compareField(report, "GPA / Marks", original->gpa, uploadedCert.gpa);
    compareField(report, "PDF SHA256 Hash", original->pdfHash, uploadedCert.pdfHash);
    compareField(report, "Digital Signature", original->signature, uploadedCert.signature);
    compareField(report, "Issuer Public Key", original->publicKey, uploadedCert.publicKey);

    report.riskScore = calculateRisk(report.tamperedFields);
    report.isAuthentic = report.tamperedFields.empty();
    report.summary = report.isAuthentic
        ? "No forensic deviation found between uploaded certificate and blockchain record."
        : "Field-level deviations prove the uploaded document was modified after issuance.";

    return report;
}

double TamperEngine::calculateRisk(const std::vector<std::string>& deviations) {
    double score = 0.0;
    for (const auto& field : deviations) {
        if (field == "PDF SHA256 Hash" || field == "Digital Signature") {
            score += 35.0;
        } else if (field == "GPA / Marks" || field == "Student Name") {
            score += 30.0;
        } else if (field == "University Name" || field == "Degree Type" ||
                   field == "Issuer ID" || field == "Issuer Name") {
            score += 25.0;
        } else {
            score += 15.0;
        }
    }
    return std::min(score, 100.0);
}

} // namespace detection
} // namespace credsure
