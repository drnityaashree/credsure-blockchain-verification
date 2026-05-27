#include <credsure/forensic/ReportWriter.h>

#include <direct.h>
#include <fstream>

namespace credsure {
namespace forensic {

std::string ReportWriter::writeTextReport(
    const verification::VerificationResult& result,
    const std::string& certID,
    const std::string& directory) {
    _mkdir("forensic");
    _mkdir(directory.c_str());

    const std::string path = directory + "/" + certID + "_forensic_report.txt";
    std::ofstream out(path);
    if (!out.is_open()) {
        return "";
    }

    out << "CredSure Forensic Verification Report\n";
    out << "Certificate ID: " << certID << "\n";
    out << "Timestamp: " << result.forensicReport.timestamp << "\n";
    out << "Decision: " << result.decision << "\n";
    out << "Authentic: " << (result.authentic ? "YES" : "NO") << "\n";
    out << "Blockchain Valid: " << (result.blockchainValid ? "YES" : "NO") << "\n";
    out << "Hash Matched: " << (result.hashMatched ? "YES" : "NO") << "\n";
    out << "Signature Valid: " << (result.signatureValid ? "YES" : "NO") << "\n";
    out << "Risk Score: " << result.forensicReport.riskScore << "%\n\n";
    out << "Summary: " << result.forensicReport.summary << "\n\n";

    out << "Field-Level Differences\n";
    if (result.forensicReport.fieldDifferences.empty()) {
        out << "- None\n";
    } else {
        for (const auto& diff : result.forensicReport.fieldDifferences) {
            out << "- " << diff.fieldName << "\n";
            out << "  Original: " << diff.originalValue << "\n";
            out << "  Uploaded: " << diff.modifiedValue << "\n";
        }
    }

    return path;
}

} // namespace forensic
} // namespace credsure
