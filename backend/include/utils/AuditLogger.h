#ifndef AUDIT_LOGGER_H
#define AUDIT_LOGGER_H

#include <string>
#include <vector>

/**
 * @brief Handles Forensic Auditing for CredSure.
 * 
 * Records every verification event into a persistent, 
 * time-stamped audit trail.
 */
class AuditLogger {
public:
    struct AuditRecord {
        std::string timestamp;
        std::string certID;
        std::string status;     // "AUTHENTIC" or "TAMPERED"
        double riskScore;
        std::string ipAddress;  // Simulated requester identity
    };

    /**
     * @brief Logs a new verification event to the audit/ directory.
     * @param record The audit data to save.
     */
    static bool logEvent(const AuditRecord& record);

    /**
     * @brief Retrieves historical audit records for a specific certificate.
     */
    static std::vector<AuditRecord> getHistory(const std::string& certID);
};

#endif // AUDIT_LOGGER_H
