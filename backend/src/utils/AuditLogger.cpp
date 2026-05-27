#include "../../include/utils/AuditLogger.h"
#include <fstream>
#include <iostream>
#include <ctime>

bool AuditLogger::logEvent(const AuditRecord& record) {
    // Open the audit file in Append Mode
    std::ofstream auditFile("audit/master_audit.log", std::ios::app);
    
    if (!auditFile.is_open()) {
        std::cerr << "[ERROR] Could not open Audit Log for writing!" << std::endl;
        return false;
    }

    // Format the log entry: [TIMESTAMP] | CERT_ID | STATUS | RISK_SCORE
    auditFile << "[" << record.timestamp << "] | "
              << "CertID: " << record.certID << " | "
              << "Status: " << record.status << " | "
              << "Risk: " << record.riskScore << "% | "
              << "IP: " << record.ipAddress << std::endl;

    auditFile.close();
    std::cout << "[AUDIT] Event successfully logged for " << record.certID << std::endl;
    return true;
}

std::vector<AuditLogger::AuditRecord> AuditLogger::getHistory(const std::string& certID) {
    // In a real implementation, this would parse the audit log file 
    // and filter records matching the certID.
    std::vector<AuditRecord> history;
    return history;
}
