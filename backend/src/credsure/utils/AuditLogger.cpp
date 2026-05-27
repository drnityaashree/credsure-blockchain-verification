#include <credsure/utils/AuditLogger.h>

#include <direct.h>
#include <fstream>
#include <sstream>

namespace credsure {
namespace utils {

std::string AuditLogger::logFilePath_ = "audit/master_audit.log";

void AuditLogger::rotateIfNeeded() {
    _mkdir("audit");
}

bool AuditLogger::logEvent(const AuditRecord& record) {
    rotateIfNeeded();
    std::ofstream out(logFilePath_, std::ios::app);
    if (!out.is_open()) {
        return false;
    }

    out << record.timestamp << "|"
        << record.certID << "|"
        << record.eventType << "|"
        << record.status << "|"
        << record.riskScore << "|"
        << record.ipAddress << "|"
        << record.details << "\n";
    return true;
}

std::vector<AuditRecord> AuditLogger::getHistory(const std::string& certID) {
    std::vector<AuditRecord> records;
    std::ifstream in(logFilePath_);
    std::string line;

    while (std::getline(in, line)) {
        std::stringstream ss(line);
        AuditRecord record;
        std::string risk;

        std::getline(ss, record.timestamp, '|');
        std::getline(ss, record.certID, '|');
        std::getline(ss, record.eventType, '|');
        std::getline(ss, record.status, '|');
        std::getline(ss, risk, '|');
        std::getline(ss, record.ipAddress, '|');
        std::getline(ss, record.details);

        try {
            record.riskScore = std::stod(risk);
        } catch (...) {
            record.riskScore = 0.0;
        }

        if (record.certID == certID) {
            records.push_back(record);
        }
    }
    return records;
}

void AuditLogger::setLogDirectory(const std::string& directory) {
    _mkdir(directory.c_str());
    logFilePath_ = directory + "/master_audit.log";
}

} // namespace utils
} // namespace credsure
