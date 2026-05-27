#include "../../include/detection/TamperEngine.h"
#include <iostream>
#include <ctime>

TamperEngine::ForensicReport TamperEngine::analyze(const Certificate& uploadedCert, const Blockchain& chain) {
    ForensicReport report;
    report.isAuthentic = false;
    report.riskScore = 0.0;
    
    // 1. Find the original record in the blockchain
    const auto& blocks = chain.getChain();
    Certificate original;
    bool found = false;

    for (const auto& block : blocks) {
        for (const auto& cert : block.certificates) {
            if (cert.certID == uploadedCert.certID) {
                original = cert;
                found = true;
                break;
            }
        }
        if (found) break;
    }

    if (!found) {
        report.riskScore = 100.0; // Unknown ID is a major red flag
        report.tamperedFields.push_back("Certificate ID (Not found in Blockchain)");
        return report;
    }

    // 2. Field-level Forensic Comparison
    if (uploadedCert.studentName != original.studentName) {
        report.tamperedFields.push_back("Student Name");
        report.riskScore += 40.0;
    }
    if (uploadedCert.gpa != original.gpa) {
        report.tamperedFields.push_back("GPA / Marks");
        report.riskScore += 50.0;
    }
    if (uploadedCert.universityName != original.universityName) {
        report.tamperedFields.push_back("University Name");
        report.riskScore += 30.0;
    }
    if (uploadedCert.issueDate != original.issueDate) {
        report.tamperedFields.push_back("Issue Date");
        report.riskScore += 20.0;
    }

    // 3. Final Verdict
    if (report.tamperedFields.empty()) {
        report.isAuthentic = true;
        report.riskScore = 0.0;
    } else {
        if (report.riskScore > 100.0) report.riskScore = 100.0;
    }

    return report;
}

double TamperEngine::calculateRisk(const std::vector<std::string>& deviations) {
    // Advanced risk calculation could go here (e.g., AI-based weighting)
    return deviations.size() * 25.0; 
}
