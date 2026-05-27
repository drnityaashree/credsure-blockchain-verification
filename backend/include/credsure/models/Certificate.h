#ifndef CREDSURE_MODELS_CERTIFICATE_H
#define CREDSURE_MODELS_CERTIFICATE_H

#include <string>
#include <vector>

namespace credsure {
namespace models {

struct Certificate {
    std::string certID;
    std::string studentName;
    std::string universityName;
    std::string issuerID;
    std::string issuerName;
    std::string issuerType;
    std::string degreeType;
    std::string major;
    std::string issueDate;
    std::string gpa;
    std::string pdfHash;
    std::string signature;
    std::string publicKey;
    std::string fieldHashes;
    bool isTampered{false};
    double fraudRiskScore{0.0};

    Certificate() = default;

    Certificate(const std::string& id, const std::string& student,
                const std::string& university, const std::string& degree,
                const std::string& major, const std::string& date,
                const std::string& gpa)
        : certID(id), studentName(student), universityName(university),
          degreeType(degree), major(major), issueDate(date), gpa(gpa) {}

    std::string canonicalPayload() const;
    std::string serialize() const;
    static Certificate deserialize(const std::string& line);

    std::string toString() const {
        return certID + "|" + studentName + "|" + universityName + "|" +
               issuerID + "|" + issuerName + "|" + issuerType + "|" +
               degreeType + "|" + major + "|" + issueDate + "|" + gpa + "|" +
               pdfHash + "|" + signature + "|" + publicKey + "|" + fieldHashes;
    }
};

} // namespace models
} // namespace credsure

#endif
