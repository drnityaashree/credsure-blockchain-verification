#ifndef CREDSURE_DETECTION_TAMPER_ENGINE_H
#define CREDSURE_DETECTION_TAMPER_ENGINE_H

#include <string>
#include <vector>
#include <credsure/models/Certificate.h>
#include <credsure/core/Blockchain.h>

namespace credsure {
namespace detection {

class TamperEngine {
public:
    struct FieldDifference {
        std::string fieldName;
        std::string originalValue;
        std::string modifiedValue;
    };

    struct Report {
        bool isAuthentic{false};
        double riskScore{0.0};
        std::vector<std::string> tamperedFields;
        std::vector<FieldDifference> fieldDifferences;
        std::string timestamp;
        std::string originalValue;
        std::string modifiedValue;
        std::string summary;
    };

    static Report analyze(const models::Certificate& uploadedCert, const core::Blockchain& blockchain);
private:
    static double calculateRisk(const std::vector<std::string>& deviations);
};

} // namespace detection
} // namespace credsure

#endif
