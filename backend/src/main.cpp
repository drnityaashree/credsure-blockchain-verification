#include <iostream>
#include "../include/core/Blockchain.h"
#include "../include/detection/TamperEngine.h"

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "🚀 CREDSURE: BLOCKCHAIN ENGINE ONLINE" << std::endl;
    std::cout << "========================================" << std::endl;

    // 1. Initialize Blockchain
    Blockchain credSure(3);

    // 2. Create a Valid Record
    std::vector<Certificate> studentRecords;
    Certificate original;
    original.certID = "BNM-2024-001";
    original.studentName = "Nityashree";
    original.gpa = "9.8"; 
    studentRecords.push_back(original);

    std::cout << "\n[ACTION] Adding Valid Marks Card to Blockchain..." << std::endl;
    credSure.addBlock(studentRecords);

    // 3. SIMULATED FORGERY ATTACK (Scenario: Student edits PDF to change GPA)
    std::cout << "\n[ATTACK] Someone modified the PDF GPA from 9.8 to 9.9!" << std::endl;
    Certificate forgedCert = original;
    forgedCert.gpa = "9.9"; // The Tamper!

    // 4. RUN FORENSIC ANALYSIS
    std::cout << "\n[FORENSIC] Analyzing Uploaded Document..." << std::endl;
    TamperEngine::ForensicReport report = TamperEngine::analyze(forgedCert, credSure);

    if (report.isAuthentic) {
        std::cout << "✅ Result: Document is Authentic." << std::endl;
    } else {
        std::cout << "❌ RESULT: TAMPER DETECTED!" << std::endl;
        std::cout << "   - Fraud Risk Score: " << report.riskScore << "%" << std::endl;
        std::cout << "   - Tampered Fields: ";
        for (const auto& field : report.tamperedFields) {
            std::cout << "[" << field << "] ";
        }
        std::cout << std::endl;
    }

    std::cout << "\n========================================" << std::endl;
    return 0;
}
