#ifndef CREDSURE_UTILS_AUDIT_LOGGER_H
#define CREDSURE_UTILS_AUDIT_LOGGER_H

#include <string>
#include <vector>
#include <ctime>

namespace credsure {
namespace utils {

struct AuditRecord {
    std::string timestamp;
    std::string certID;
    std::string eventType;
    std::string status;
    double riskScore{0.0};
    std::string ipAddress;
    std::string details;
};

class AuditLogger {
private:
    static std::string logFilePath_;
    static void rotateIfNeeded();
public:
    static bool logEvent(const AuditRecord& record);
    static std::vector<AuditRecord> getHistory(const std::string& certID);
    static void setLogDirectory(const std::string& directory);
};

} // namespace utils
} // namespace credsure

#endif
