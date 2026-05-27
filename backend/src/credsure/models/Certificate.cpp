#include <credsure/models/Certificate.h>

#include <sstream>
#include <stdexcept>

namespace credsure {
namespace models {

namespace {

std::string escapeField(const std::string& value) {
    std::string out;
    for (char ch : value) {
        if (ch == '\\' || ch == '|' || ch == '\n' || ch == '\r') {
            out.push_back('\\');
            if (ch == '\n') out.push_back('n');
            else if (ch == '\r') out.push_back('r');
            else out.push_back(ch);
        } else {
            out.push_back(ch);
        }
    }
    return out;
}

std::string unescapeField(const std::string& value) {
    std::string out;
    bool escaping = false;
    for (char ch : value) {
        if (escaping) {
            if (ch == 'n') out.push_back('\n');
            else if (ch == 'r') out.push_back('\r');
            else out.push_back(ch);
            escaping = false;
        } else if (ch == '\\') {
            escaping = true;
        } else {
            out.push_back(ch);
        }
    }
    return out;
}

std::vector<std::string> splitEscaped(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool escaping = false;

    for (char ch : line) {
        if (escaping) {
            current.push_back('\\');
            current.push_back(ch);
            escaping = false;
        } else if (ch == '\\') {
            escaping = true;
        } else if (ch == '|') {
            fields.push_back(unescapeField(current));
            current.clear();
        } else {
            current.push_back(ch);
        }
    }

    if (escaping) {
        current.push_back('\\');
    }
    fields.push_back(unescapeField(current));
    return fields;
}

} // namespace

std::string Certificate::canonicalPayload() const {
    return certID + "|" + studentName + "|" + universityName + "|" +
           issuerID + "|" + issuerName + "|" + issuerType + "|" +
           degreeType + "|" + major + "|" + issueDate + "|" + gpa;
}

std::string Certificate::serialize() const {
    return escapeField(certID) + "|" +
           escapeField(studentName) + "|" +
           escapeField(universityName) + "|" +
           escapeField(issuerID) + "|" +
           escapeField(issuerName) + "|" +
           escapeField(issuerType) + "|" +
           escapeField(degreeType) + "|" +
           escapeField(major) + "|" +
           escapeField(issueDate) + "|" +
           escapeField(gpa) + "|" +
           escapeField(pdfHash) + "|" +
           escapeField(signature) + "|" +
           escapeField(publicKey) + "|" +
           escapeField(fieldHashes);
}

Certificate Certificate::deserialize(const std::string& line) {
    const auto fields = splitEscaped(line);
    if (fields.size() < 10) {
        throw std::runtime_error("Invalid serialized certificate record");
    }

    Certificate cert;
    cert.certID = fields[0];
    cert.studentName = fields[1];
    cert.universityName = fields[2];

    if (fields.size() >= 14) {
        cert.issuerID = fields[3];
        cert.issuerName = fields[4];
        cert.issuerType = fields[5];
        cert.degreeType = fields[6];
        cert.major = fields[7];
        cert.issueDate = fields[8];
        cert.gpa = fields[9];
        cert.pdfHash = fields[10];
        cert.signature = fields[11];
        cert.publicKey = fields[12];
        cert.fieldHashes = fields[13];
    } else {
        cert.issuerID = fields[2];
        cert.issuerName = fields[2];
        cert.issuerType = "LEGACY";
        cert.degreeType = fields[3];
        cert.major = fields[4];
        cert.issueDate = fields[5];
        cert.gpa = fields[6];
        cert.pdfHash = fields[7];
        cert.signature = fields[8];
        cert.publicKey = fields[9];
        if (fields.size() > 10) {
            cert.fieldHashes = fields[10];
        }
    }
    return cert;
}

} // namespace models
} // namespace credsure
