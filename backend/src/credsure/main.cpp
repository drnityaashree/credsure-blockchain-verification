#include <credsure/application/CredSureApp.h>
#include <credsure/security/HashEngine.h>

#include <ctime>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void printUsage() {
    std::cout
        << "CredSure C++ Engine v2.0\n"
        << "Usage:\n"
        << "  CredSure_Engine demo\n"
        << "  CredSure_Engine issuers\n"
        << "  CredSure_Engine issue <issuerID> <certID> <studentName> <university/platform> <course/degree> <major> <issueDate> <gpa>\n"
        << "  CredSure_Engine verify <certID> <studentName> <university> <degree> <major> <issueDate> <gpa> [qrPayload]\n";
}

credsure::models::Certificate fromArgs(char* argv[], int start) {
    credsure::models::Certificate cert;
    cert.certID = argv[start];
    cert.studentName = argv[start + 1];
    cert.universityName = argv[start + 2];
    cert.degreeType = argv[start + 3];
    cert.major = argv[start + 4];
    cert.issueDate = argv[start + 5];
    cert.gpa = argv[start + 6];
    return cert;
}

std::string valueFromPayload(const std::string& payload, const std::string& key) {
    const std::string marker = key + "=";
    const auto start = payload.find(marker);
    if (start == std::string::npos) return "";
    const auto valueStart = start + marker.size();
    const auto end = payload.find('|', valueStart);
    return payload.substr(valueStart, end == std::string::npos ? std::string::npos : end - valueStart);
}

std::string makeVerificationId(const std::string& certID) {
    return credsure::security::HashEngine::SHA256(
        certID + "|" + std::to_string(static_cast<long long>(std::time(nullptr)))).substr(0, 16);
}

void printIssued(const credsure::models::Certificate& cert) {
    std::cout << "ISSUED\n";
    std::cout << "Certificate ID: " << cert.certID << "\n";
    std::cout << "Student: " << cert.studentName << "\n";
    std::cout << "Issuer ID: " << cert.issuerID << "\n";
    std::cout << "Issuer Name: " << cert.issuerName << "\n";
    std::cout << "Issuer Type: " << cert.issuerType << "\n";
    std::cout << "University: " << cert.universityName << "\n";
    std::cout << "Degree: " << cert.degreeType << "\n";
    std::cout << "Major: " << cert.major << "\n";
    std::cout << "Issue Date: " << cert.issueDate << "\n";
    std::cout << "GPA: " << cert.gpa << "\n";
    std::cout << "SHA256: " << cert.pdfHash << "\n";
    std::cout << "Field Hashes: " << cert.fieldHashes << "\n";
    std::cout << "Signature: " << cert.signature << "\n";
    std::cout << "Public Key: " << cert.publicKey << "\n";
    std::cout << "QR Payload: storage/qr_codes/" << cert.certID << ".qrpayload\n";
}

void printVerification(
    const credsure::verification::VerificationResult& result,
    const std::string& reportPath,
    const std::string& verificationId,
    bool qrPayloadMatched) {
    std::cout << "VERIFICATION RESULT\n";
    std::cout << "Verification ID: " << verificationId << "\n";
    std::cout << "Decision: " << result.decision << "\n";
    std::cout << "Authentic: " << (result.authentic ? "YES" : "NO") << "\n";
    std::cout << "Blockchain Valid: " << (result.blockchainValid ? "YES" : "NO") << "\n";
    std::cout << "Hash Matched: " << (result.hashMatched ? "YES" : "NO") << "\n";
    std::cout << "Signature Valid: " << (result.signatureValid ? "YES" : "NO") << "\n";
    std::cout << "QR Payload Match: " << (qrPayloadMatched ? "YES" : "NO") << "\n";
    std::cout << "Risk Score: " << result.forensicReport.riskScore << "%\n";
    std::cout << "Detection Time: " << result.forensicReport.timestamp << "\n";

    for (const auto& diff : result.forensicReport.fieldDifferences) {
        std::cout << "Tampered Field: " << diff.fieldName
                  << " | Original: " << diff.originalValue
                  << " | Uploaded: " << diff.modifiedValue << "\n";
    }

    std::cout << "Report: " << reportPath << "\n";
}

int runDemo() {
    credsure::application::CredSureApp app;

    credsure::models::Certificate original;
    original.certID = "BNMIT-2026-CSE-001";
    original.studentName = "Nityashree";
    original.universityName = "BNMIT";
    original.issuerID = "BNMIT";
    original.degreeType = "B.E.";
    original.major = "Computer Science";
    original.issueDate = "2026-05-13";
    original.gpa = "9.80";

    const auto issued = app.issueCertificate(original);
    printIssued(issued);

    // Simulate a forged certificate
    auto forged = issued;
    forged.studentName = "Nitya Shree";
    forged.gpa = "9.95";
    forged.pdfHash = credsure::security::HashEngine::SHA256(forged.canonicalPayload());

    std::string reportPath;
    const auto result = app.verifyCertificate(forged, reportPath);
    std::cout << "\n";
    printVerification(result, reportPath, makeVerificationId(forged.certID), false);
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 0;
    }

    const std::string command = argv[1];
    credsure::application::CredSureApp app;

    if (command == "demo") {
        return runDemo();
    }

    if (command == "issuers") {
        for (const auto& issuer : app.listTrustedIssuers()) {
            std::cout << issuer.issuerID << " | "
                      << issuer.issuerName << " | "
                      << issuer.issuerType << " | "
                      << (issuer.trusted ? "TRUSTED" : "UNTRUSTED") << "\n";
        }
        return 0;
    }

    if (command == "issue") {
        if (argc != 10 && argc != 9) {
            printUsage();
            return 1;
        }
        const std::string issuerID = argc == 10 ? argv[2] : argv[4];
        try {
            const auto issued = app.issueCertificate(issuerID, fromArgs(argv, argc == 10 ? 3 : 2));
            printIssued(issued);
            return 0;
        } catch (const std::exception& ex) {
            std::cerr << "ISSUE FAILED: " << ex.what() << "\n";
            return 2;
        }
    }

    if (command == "verify") {
        if (argc < 9) {
            printUsage();
            return 1;
        }

        auto uploaded = fromArgs(argv, 2);
        const std::string qrPayload = argc >= 10 ? argv[9] : "";

        // Look up the original certificate from the blockchain
        credsure::models::Certificate original;
        bool qrPayloadMatched = false;

        if (app.findCertificate(uploaded.certID, original)) {
            // Copy cryptographic fields from the original record so we can verify
            uploaded.issuerID = original.issuerID;
            uploaded.issuerName = original.issuerName;
            uploaded.issuerType = original.issuerType;
            uploaded.publicKey = original.publicKey;
            uploaded.signature = original.signature;

            // Recalculate hash from the UPLOADED (possibly modified) data
            uploaded.pdfHash = credsure::security::HashEngine::SHA256(uploaded.canonicalPayload());

            // QR payload verification
            const std::string qrCertID = valueFromPayload(qrPayload, "CERT_ID");
            const std::string qrHash = valueFromPayload(qrPayload, "HASH");
            qrPayloadMatched = !qrPayload.empty() &&
                               qrCertID == uploaded.certID &&
                               qrHash == original.pdfHash &&
                               qrHash == uploaded.pdfHash;
        }

        std::string reportPath;
        const auto result = app.verifyCertificate(uploaded, reportPath);
        printVerification(result, reportPath, makeVerificationId(uploaded.certID), qrPayloadMatched);
        return 0;
    }

    printUsage();
    return 1;
}
